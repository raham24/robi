# Makefile for Robi - Obstacle Avoiding Robot

CC = gcc
CFLAGS = -Wall -Wextra -g -I.
LIBS = -lbcm2835 -lm -lpthread

# Common source files (I2C and PWM layer)
COMMON_DIR = common
COMMON_SOURCES = $(COMMON_DIR)/I2C.c $(COMMON_DIR)/PWM.c
COMMON_OBJECTS = $(COMMON_SOURCES:.c=.o)

# Motor control files (MotorHat and Robot layer)
MOTOR_DIR = motor
MOTOR_SOURCES = $(MOTOR_DIR)/MotorHat.c $(MOTOR_DIR)/Robot.c
MOTOR_OBJECTS = $(MOTOR_SOURCES:.c=.o)

# Servo control files (ServoHat layer)
SERVO_DIR = servo
SERVO_SOURCES = $(SERVO_DIR)/ServoHat.c
SERVO_OBJECTS = $(SERVO_SOURCES:.c=.o)

# Sensor files (Distance sensor layer)
SENSOR_DIR = sensor
SENSOR_SOURCES = $(SENSOR_DIR)/DistanceSensor.c
SENSOR_OBJECTS = $(SENSOR_SOURCES:.c=.o)

# Main executable
EXECUTABLE = robi

# All object files needed for main
ALL_OBJECTS = $(COMMON_OBJECTS) $(MOTOR_OBJECTS) $(SERVO_OBJECTS) $(SENSOR_OBJECTS) main.o

all: $(EXECUTABLE)

# Build main executable with all dependencies
$(EXECUTABLE): $(ALL_OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

# Compile object files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Main depends on main.h
main.o: main.c main.h

clean:
	rm -f $(COMMON_OBJECTS) $(MOTOR_OBJECTS) $(SERVO_OBJECTS) $(SENSOR_OBJECTS)
	rm -f main.o
	rm -f $(EXECUTABLE)

.PHONY: all clean
