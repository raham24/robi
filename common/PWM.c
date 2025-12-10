#include<stdio.h>
#include<bcm2835.h>
#include"PWM.h"
#include"I2C.h"

/*
PWM.c - Implementation of PWM chip control

This file implements control of the PCA9685 16-channel PWM chip on the
Adafruit Motor HAT. The PCA9685 runs at 25MHz and provides 12-bit
resolution PWM on 16 channels.

Default frequency: 1600Hz (suitable for motor control)
*/

// Module-level variable to track PWM address
static unsigned int pwm_address = 0x60;

/*
Initialize the PWM chip at specified I2C address.
Sets the chip to normal operation mode and enables oscillator.

Parameters:
- address: I2C address of PCA9685 chip (typically 0x40 on Motor HAT)
*/
void PWMInit(unsigned int address) {
	pwm_address = address;
	
	printf("Initializing PWM chip at address 0x%02x...\n", address);
	
	// Set I2C slave address
	bcm2835_i2c_setSlaveAddress(address);
	
	// Wake up the PCA9685 (clear SLEEP bit in MODE1)
	// MODE1 register is at 0x00
	// Read current MODE1 value
	unsigned char mode1 = readU8(__MODE1);
	
	// Clear SLEEP bit (0x10) to wake up
	mode1 &= ~__SLEEP;
	// Also set ALLCALL bit (0x01) for addressing
	mode1 |= __ALLCALL;
	
	// Write back to MODE1
	write8(__MODE1, mode1);
	
	// Set MODE2 register for output enable
	// Bits: 2=INVRT (not inverted), 1=OCH (outputs change on ACK), 0=reserved
	// We want: outputs not inverted, change on stop bit
	write8(__MODE2, 0x04);  // 0x04 = OUTDRV (totem pole, not open drain)
	
	printf("PWM chip initialized\n");
}

/*
Set PWM frequency in Hz.
Uses the PRESCALE register to set frequency.
Formula: freq = 25MHz / 4096 / (prescale + 1)
Rearranged: prescale = 25MHz / 4096 / freq - 1

Parameters:
- freq: Desired frequency in Hz (e.g., 1600)
*/
void setPWMFreq(int freq) {
	printf("Setting PWM frequency to %d Hz...\n", freq);
	
	// Calculate prescale value
	// freq_in = 25MHz / (4096 * (prescale + 1))
	// prescale = 25MHz / (4096 * freq) - 1
	
	float prescaleval = 25000000.0;
	prescaleval /= 4096.0;
	prescaleval /= (float)freq;
	prescaleval -= 1.0;
	
	unsigned char prescale = (unsigned char)(prescaleval + 0.5);  // Round to nearest
	
	printf("Prescale value: %d\n", prescale);
	
	// Get current MODE1 value
	unsigned char oldmode = readU8(__MODE1);
	
	// Set SLEEP bit to enter sleep mode (required to change prescale)
	unsigned char newmode = (oldmode | __SLEEP);
	write8(__MODE1, newmode);
	
	// Set the prescaler
	write8(__PRESCALE, prescale);
	
	// Set MODE1 back to normal operation, clear SLEEP bit
	write8(__MODE1, oldmode);
	
	// Wait for oscillator to stabilize (per PCA9685 datasheet)
	bcm2835_delay(5);
	
	printf("PWM frequency set\n");
}

/*
Set PWM value for a single channel.
12-bit resolution: on and off values range from 0-4095.

The PWM timing within a 4096-step period:
- on: When the pulse starts (0-4095)
- off: When the pulse ends (0-4095)
- Duty cycle = (off - on) / 4096

Example: Motor at 50% speed:
- on = 0
- off = 2048
- Duration = 2048 steps out of 4096

Parameters:
- channel: PWM channel 0-15
- on: Start time of pulse (0-4095)
- off: End time of pulse (0-4095)
*/
void setPWM(int channel, int on, int off) {
	// Clamp values to 12-bit range
	if (on < 0) on = 0;
	if (on > 4095) on = 4095;
	if (off < 0) off = 0;
	if (off > 4095) off = 4095;
	
	// Calculate register addresses for this channel
	// Each channel has 4 registers: ON_L, ON_H, OFF_L, OFF_H
	// Base register for channel 0 is 0x06, each channel adds 4 bytes
	unsigned char on_l_reg = __LED0_ON_L + 4 * channel;
	unsigned char on_h_reg = __LED0_ON_H + 4 * channel;
	unsigned char off_l_reg = __LED0_OFF_L + 4 * channel;
	unsigned char off_h_reg = __LED0_OFF_H + 4 * channel;
	
	// Write ON value (12-bit)
	write8(on_l_reg, on & 0xFF);        // Low byte of ON time
	write8(on_h_reg, (on >> 8) & 0x0F); // High 4 bits of ON time
	
	// Write OFF value (12-bit)
	write8(off_l_reg, off & 0xFF);        // Low byte of OFF time
	write8(off_h_reg, (off >> 8) & 0x0F); // High 4 bits of OFF time
}

/*
Set PWM value for all 16 channels simultaneously.
Useful for updating all channels with same values.

Parameters:
- on: Start time of pulse (0-4095) for all channels
- off: End time of pulse (0-4095) for all channels
*/
void setAllPWM(int on, int off) {
	// Clamp values to 12-bit range
	if (on < 0) on = 0;
	if (on > 4095) on = 4095;
	if (off < 0) off = 0;
	if (off > 4095) off = 4095;
	
	// ALL_LED registers: 0xFA (ON_L), 0xFB (ON_H), 0xFC (OFF_L), 0xFD (OFF_H)
	write8(__ALL_LED_ON_L, on & 0xFF);
	write8(__ALL_LED_ON_H, (on >> 8) & 0x0F);
	write8(__ALL_LED_OFF_L, off & 0xFF);
	write8(__ALL_LED_OFF_H, (off >> 8) & 0x0F);
}

/*
Set a digital pin on the Motor HAT.
Parameters:
- pin: Pin number (PWM channel) to set
- value: 0 (off) or 1 (on)

This sets a pin to full on or full off using special PWM values:
- Full on (1): ON register set to 4096 (0x1000 bit set = always on)
- Full off (0): ON at 0, OFF at 0 (never on)
*/
void setPin(unsigned char pin, unsigned char value) {
	if (value) {
		// Full on: Set ON_H bit 4 to 1 (0x1000 means always on regardless of count)
		// This is done by setting ON value with high bit 4 set
		unsigned char on_l = 0;
		unsigned char on_h = 0x10;  // Bit 4 set = always on
		
		// Get register addresses for this channel
		unsigned char on_l_reg = __LED0_ON_L + 4 * pin;
		unsigned char on_h_reg = __LED0_ON_H + 4 * pin;
		unsigned char off_l_reg = __LED0_OFF_L + 4 * pin;
		unsigned char off_h_reg = __LED0_OFF_H + 4 * pin;
		
		write8(on_l_reg, on_l);
		write8(on_h_reg, on_h);
		write8(off_l_reg, 0);
		write8(off_h_reg, 0);
	} else {
		// Full off: Set OFF_H bit 4 to 1 (means always off)
		unsigned char off_l = 0;
		unsigned char off_h = 0x10;  // Bit 4 set = always off
		
		// Get register addresses for this channel
		unsigned char on_l_reg = __LED0_ON_L + 4 * pin;
		unsigned char on_h_reg = __LED0_ON_H + 4 * pin;
		unsigned char off_l_reg = __LED0_OFF_L + 4 * pin;
		unsigned char off_h_reg = __LED0_OFF_H + 4 * pin;
		
		write8(on_l_reg, 0);
		write8(on_h_reg, 0);
		write8(off_l_reg, off_l);
		write8(off_h_reg, off_h);
	}
}
