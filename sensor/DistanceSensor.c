#include<stdio.h>
#include<math.h>
#include<bcm2835.h>
#include<sys/time.h>
#include"DistanceSensor.h"
#include"../common/I2C.h"

/*
DistanceSensor.c - Implementation of distance sensor control

This implements ultrasonic distance measurement using GPIO pins.
Matches the Python sensor.py implementation.

Timing calculations (from sensor.py):
- Speed of sound: 343 m/s = 34300 cm/s
- Distance = pulse_duration (seconds) * 17150 cm/s
- Factor 17150 = 34300 / 2 (dividing by 2 for round trip)
*/

// Maximum time to wait for echo (1 second timeout)
#define TIMEOUT_US 1000000

/*
Get current time in seconds (double precision).
Matches Python's time.time() function.
*/
static double getTime() {
	struct timeval tv;
	gettimeofday(&tv, NULL);
	return (double)tv.tv_sec + (double)tv.tv_usec / 1000000.0;
}

/*
Initialize the distance sensor with GPIO pins.
*/
DistanceSensor initDistanceSensor(unsigned char trig_pin,
                                   unsigned char echo_pin,
                                   int i2c_address) {
	DistanceSensor sensor;

	sensor.trig_pin = trig_pin;
	sensor.echo_pin = echo_pin;
	sensor.i2c_address = i2c_address;
	sensor.last_distance_cm = 0.0;

	printf("Initializing Distance Sensor...\n");
	printf("  Trig Pin: GPIO %d (BCM)\n", trig_pin);
	printf("  Echo Pin: GPIO %d (BCM)\n", echo_pin);
	printf("  I2C Address: 0x%02x\n", i2c_address);

	// Initialize bcm2835 library if not already done
	if (!bcm2835_init()) {
		printf("Error: bcm2835_init failed. Are you running as root?\n");
		return sensor;
	}

	// Set up Trig pin as output
	bcm2835_gpio_fsel(trig_pin, BCM2835_GPIO_FSEL_OUTP);
	bcm2835_gpio_write(trig_pin, LOW);

	// Set up Echo pin as input
	bcm2835_gpio_fsel(echo_pin, BCM2835_GPIO_FSEL_INPT);

	printf("Distance Sensor initialized\n");

	// Small delay to let sensor settle
	bcm2835_delay(50);

	return sensor;
}

/*
Measure distance using ultrasonic sensor.
Implementation matches sensor.py logic.
*/
float measureDistance(DistanceSensor* sensor) {
	double pulse_start = 0.0, pulse_end = 0.0;
	double pulse_duration, distance_cm;
	double timeout_start;

	// Set TRIG to LOW initially (matches sensor.py line 14)
	bcm2835_gpio_write(sensor->trig_pin, LOW);
	bcm2835_delayMicroseconds(2);

	// Send 10μs trigger pulse (matches sensor.py lines 18-22)
	bcm2835_gpio_write(sensor->trig_pin, HIGH);
	bcm2835_delayMicroseconds(10);  // 0.00001 seconds = 10 microseconds
	bcm2835_gpio_write(sensor->trig_pin, LOW);

	// Wait for Echo pin to go HIGH and capture start time
	// Matches sensor.py lines 24-26
	timeout_start = getTime();
	while (bcm2835_gpio_lev(sensor->echo_pin) == LOW) {
		pulse_start = getTime();
		if ((pulse_start - timeout_start) > 1.0) {  // 1 second timeout
			printf("Timeout waiting for echo start\n");
			return 0.0;
		}
	}

	// Wait for Echo pin to go LOW and capture end time
	// Matches sensor.py lines 28-29
	timeout_start = getTime();
	while (bcm2835_gpio_lev(sensor->echo_pin) == HIGH) {
		pulse_end = getTime();
		if ((pulse_end - timeout_start) > 1.0) {  // 1 second timeout
			printf("Timeout waiting for echo end\n");
			return 0.0;
		}
	}

	// Calculate distance (matches sensor.py lines 30-33)
	pulse_duration = pulse_end - pulse_start;
	distance_cm = pulse_duration * 17150.0;  // Speed of sound / 2
	distance_cm = round(distance_cm * 100.0) / 100.0;  // Round to 2 decimal places

	// Store last distance
	sensor->last_distance_cm = distance_cm;

	return distance_cm;
}

/*
Get the last measured distance.
*/
float getLastDistance(DistanceSensor* sensor) {
	return sensor->last_distance_cm;
}

/*
Cleanup distance sensor GPIO pins.
*/
void cleanupDistanceSensor(DistanceSensor* sensor) {
	// Set pins back to input to avoid any conflicts
	bcm2835_gpio_fsel(sensor->trig_pin, BCM2835_GPIO_FSEL_INPT);
	bcm2835_gpio_fsel(sensor->echo_pin, BCM2835_GPIO_FSEL_INPT);

	printf("Distance sensor GPIO pins released\n");
}