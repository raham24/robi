/*
 * main.h - Header file for obstacle-avoiding robot
 *
 * This header defines constants and function prototypes for the
 * autonomous obstacle avoidance robot system.
 */

#ifndef MAIN_H
#define MAIN_H

// Robot movement parameters
#define DRIVE_SPEED 100           // Forward driving speed (0-255)
#define TURN_SPEED 60            // Turning speed (0-255)
#define OBSTACLE_THRESHOLD_CM 45.0 // Distance threshold for obstacle detection (cm)

// Audio file path
#define AUDIO_FILE "/home/pi/CLibrary/obstacle.mp3"

// Function prototypes
void signalHandler(int signum);
void* distanceMonitorThread(void* arg);
void playObstacleSound(void);
int scanForBestDirection(void);
void obstacleAvoidance(void);

#endif /* MAIN_H */
