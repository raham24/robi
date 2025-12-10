#include<stdio.h>
#include<stdlib.h>
#include<unistd.h>
#include<bcm2835.h>
#include<signal.h>
#include<pthread.h>
#include<stdbool.h>

// Common
#include"common/PWM.h"
#include"common/I2C.h"

// Movement
#include"motor/Robot.h"
#include"motor/MotorHat.h"

// Servo
#include"servo/ServoHat.h"

// IR Sensor
#include"sensor/DistanceSensor.h"

#include"main.h"

// Global state
Robot g_robot;
Servo g_servo;
DistanceSensor g_sensor;
volatile float g_current_distance = 1000.0;  // Start with large value
volatile bool g_should_stop = false;
pthread_mutex_t g_distance_mutex = PTHREAD_MUTEX_INITIALIZER;


// Signal handler for graceful shutdown.
// Ensures motors are stopped and resources released on Ctrl+C.

void signalHandler(int signum __attribute__((unused))) {
	printf("\n\nShutdown signal received. Stopping robot...\n");
	g_should_stop = true;
	robotStop(&g_robot);
	releaseServo(&g_servo);
	cleanupDistanceSensor(&g_sensor);
	bcm2835_close();
	exit(0);
}


// Play obstacle warning sound in background

void playObstacleSound() {
	system("mpg123 -q -a hw:3,0 -f 50000 " AUDIO_FILE " > /dev/null 2>&1 &");
}


// Thread function: Continuously monitors distance sensor

void* distanceMonitorThread(void* arg __attribute__((unused))) {
	
	float distance;

	while (!g_should_stop) {
		distance = measureDistance(&g_sensor);

		// Update global distance with mutex protection
		pthread_mutex_lock(&g_distance_mutex);

		if (distance > 0.0) {
			g_current_distance = distance;
		}

		pthread_mutex_unlock(&g_distance_mutex);

		// Small delay between readings
		usleep(50000);  // 50ms
	}

	return NULL;
}


// Scan left and right to determine best direction.
// Returns: 0 for left, 1 for right

int scanForBestDirection() {
	
	float left_distance, right_distance;

	printf("  Obstacle detected! Scanning for best direction...\n");

	// Play warning sound
	playObstacleSound();
	sleep(1);

	// Stop the robot
	robotStop(&g_robot);
	sleep(1);

	// Look left (20 degrees)
	printf("  Looking left (20°)...\n");
	setServoAngle(&g_servo, 20);

	// Wait longer for servo to move and reading to stabilize
	sleep(2);

	pthread_mutex_lock(&g_distance_mutex);
	left_distance = g_current_distance;
	pthread_mutex_unlock(&g_distance_mutex);
	printf("  Left distance: %.2f cm\n", left_distance);

	// Look right (160 degrees)
	printf("  Looking right (160°)...\n");
	setServoAngle(&g_servo, 160);
	sleep(2);  // Wait longer for servo to move and reading to stabilize

	pthread_mutex_lock(&g_distance_mutex);
	right_distance = g_current_distance;
	pthread_mutex_unlock(&g_distance_mutex);
	printf("  Right distance: %.2f cm\n", right_distance);

	// Return servo to center
	printf("  Returning servo to center (90°)...\n");
	setServoAngle(&g_servo, 90);
	sleep(1);

	// Determine best direction
	if (left_distance > right_distance) {
		printf("  Decision: Turning LEFT (more space)\n");
		sleep(1);  // Wait after decision before executing turn
		return 0;  // Turn left
	} else {
		printf("  Decision: Turning RIGHT (more space)\n");
		sleep(1);  // Wait after decision before executing turn
		return 1;  // Turn right
	}
}

/*
Main obstacle avoidance logic
*/
void obstacleAvoidance() {
	float current_dist;
	int best_direction;
	pthread_t distance_thread;

	printf("\n=== Starting Obstacle Avoidance Mode ===\n");
	printf("Robot will drive forward and avoid obstacles\n");
	printf("Press Ctrl+C to stop\n\n");

	// Start distance monitoring thread
	if (pthread_create(&distance_thread, NULL, distanceMonitorThread, NULL) != 0) {
		printf("Failed to create distance monitoring thread\n");
		return;
	}

	// Main control loop
	while (!g_should_stop) {
		// Check current distance
		pthread_mutex_lock(&g_distance_mutex);
		current_dist = g_current_distance;
		pthread_mutex_unlock(&g_distance_mutex);

		if (current_dist < OBSTACLE_THRESHOLD_CM) {
			// Obstacle detected - scan and turn
			best_direction = scanForBestDirection();

			// Turn in the best direction
			if (best_direction == 0) {
				// Turn left
				printf("  Executing right turn...\n");
				robotRight(&g_robot, TURN_SPEED);
				usleep(500000);  // Turn for 0.5 seconds
			} else {
				// Turn right
				printf("  Executing left turn...\n");
				robotLeft(&g_robot, TURN_SPEED);
				usleep(500000);  // Turn for 0.5 seconds
			}

			printf("  Resuming forward movement...\n\n");
		}

		// Continue moving forward
		robotForward(&g_robot, DRIVE_SPEED);
		usleep(100000);  // 100ms update rate
	}

	// Wait for distance thread to finish
	pthread_join(distance_thread, NULL);
}

int main() {
	printf("=== Robi - Obstacle Avoiding Robot ===\n");
	printf("Configuration:\n");
	printf("  - Motor HAT: 0x60 (Motors 1 & 2)\n");
	printf("  - Servo HAT: 0x40 (Channel 0)\n");
	printf("  - Distance Sensor: GPIO 23/24, I2C 0x70\n");
	printf("  - Obstacle threshold: %.0f cm\n\n", OBSTACLE_THRESHOLD_CM);

	// Initialize Motor HAT
	printf("Initializing Motor HAT at I2C 0x60...\n");
	if (i2cInit(0x60) != 0) {
		printf("Failed to initialize Motor HAT\n");
		return 1;
	}

	initHat();
	initMotors();
	g_robot = initRobot(1, 2, 0, 0);
	printf("  Motors initialized\n");

	// Initialize Servo HAT (need to reinitialize I2C for different address)
	printf("Initializing Servo HAT at I2C 0x40...\n");
	if (i2cInit(0x40) != 0) {
		printf("Failed to initialize Servo HAT\n");
		return 1;
	}

	initServoHat();
	g_servo = initServo(0, 1000, 2000);
	setServoAngle(&g_servo, 90);  // Center position
	printf("  Servo initialized and centered\n");

	// Initialize Distance Sensor
	printf("Initializing Distance Sensor at GPIO 23/24...\n");
	if (i2cInit(0x70) != 0) {
		printf("Warning: I2C 0x70 initialization failed (may not be needed)\n");
	}

	g_sensor = initDistanceSensor(23, 24, 0x70);
	printf("  Distance sensor initialized\n");
	printf("  Waiting for sensor to settle...\n");
	sleep(2);

	// Register signal handler
	signal(SIGINT, signalHandler);

	// Run obstacle avoidance
	obstacleAvoidance();

	// Cleanup
	printf("\nCleaning up...\n");
	robotStop(&g_robot);
	releaseServo(&g_servo);
	cleanupDistanceSensor(&g_sensor);
	bcm2835_close();

	printf("Program exiting.\n");
	return 0;
}
