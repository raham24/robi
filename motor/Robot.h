#include<stdio.h>
#include<bcm2835.h>
#include"MotorHat.h"

#ifndef ROBOT
#define ROBOT

/*
This structure represents a two-wheeled robot with left and right motors.
It provides high-level movement abstractions (forward, backward, left, right)
that hide the complexity of motor control and trim compensation.

Similar to the Python Robot class, this allows simple movement commands
without dealing with individual motor control.
*/

typedef struct ROBOT {
	motor* left_motor;
	motor* right_motor;
	int left_trim;      // Speed offset for left motor (-10 to +10)
	int right_trim;     // Speed offset for right motor (-10 to +10)
} Robot;

/*
Initialize a robot with two motors.
Parameters:
- left_motor_id: Motor port for left wheel (typically 1, range 1-2)
- right_motor_id: Motor port for right wheel (typically 2, range 1-2)
- left_trim: Speed compensation for left motor (default 0)
- right_trim: Speed compensation for right motor (default 0)

Returns: Initialized Robot structure
*/
Robot initRobot(unsigned char left_motor_id, unsigned char right_motor_id, 
                int left_trim, int right_trim);

/*
Move robot forward at specified speed.
Parameters:
- robot: Robot structure pointer
- speed: Motor speed 0-255 (150+ recommended for sufficient torque)
*/
void robotForward(Robot* robot, unsigned char speed);

/*
Move robot backward at specified speed.
Parameters:
- robot: Robot structure pointer
- speed: Motor speed 0-255 (150+ recommended for sufficient torque)
*/
void robotBackward(Robot* robot, unsigned char speed);

/*
Spin robot left (counterclockwise).
Left motor backward, right motor forward = spin left
Parameters:
- robot: Robot structure pointer
- speed: Motor speed 0-255 (200 recommended for smooth spin)
*/
void robotLeft(Robot* robot, unsigned char speed);

/*
Spin robot right (clockwise).
Left motor forward, right motor backward = spin right
Parameters:
- robot: Robot structure pointer
- speed: Motor speed 0-255 (200 recommended for smooth spin)
*/
void robotRight(Robot* robot, unsigned char speed);

/*
Stop all robot movement immediately.
Releases both motors (sets them to neutral).
Parameters:
- robot: Robot structure pointer
*/
void robotStop(Robot* robot);

#endif

