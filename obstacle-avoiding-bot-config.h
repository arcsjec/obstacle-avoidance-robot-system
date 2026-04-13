/**
 * @file obstacle-avoiding-bot-config.h
 * @brief Configuration and constants for the obstacle-avoiding robot
 * @version 2.0
 * @date 2026-04-09
 * 
 * This header file contains all tunable parameters and constants used
 * throughout the robot control system. Modify these values to calibrate
 * the robot to your specific hardware setup.
 */

#ifndef OBSTACLE_BOT_CONFIG_H
#define OBSTACLE_BOT_CONFIG_H

#include <Arduino.h>

// ============================================================================
// PIN DEFINITIONS
// ============================================================================
/** @defgroup PinDefinitions Hardware Pin Mappings */
/** @{ */

// Ultrasonic Sensor Pins (HC-SR04)
#define TRIG_PIN        9      ///< Ultrasonic sensor trigger pin (OUTPUT)
#define ECHO_PIN        10     ///< Ultrasonic sensor echo pin (INPUT)

// Motor 1 Control Pins (L298N Driver - Left Motor)
#define MOTOR1_PIN1     2      ///< Motor 1 forward direction pin
#define MOTOR1_PIN2     3      ///< Motor 1 reverse direction pin

// Motor 2 Control Pins (L298N Driver - Right Motor)
#define MOTOR2_PIN1     4      ///< Motor 2 forward direction pin
#define MOTOR2_PIN2     5      ///< Motor 2 reverse direction pin

// PWM Speed Control Pins (Optional - for better speed control)
#define MOTOR1_PWM_PIN  11     ///< Motor 1 PWM speed control (0-255)
#define MOTOR2_PWM_PIN  6      ///< Motor 2 PWM speed control (0-255)

// Servo Motor Pin
#define SERVO_PIN       12     ///< Servo motor PWM control pin

/** @} */

// ============================================================================
// DISTANCE SENSOR CALIBRATION
// ============================================================================
/** @defgroup SensorCalibration Ultrasonic Sensor Parameters */
/** @{ */

#define SOUND_SPEED_CM_US       0.0343    ///< Speed of sound (cm/microsecond)
#define SENSOR_TIMEOUT          30000     ///< Sensor timeout in microseconds
#define SENSOR_READINGS_SAMPLES 5         ///< Number of samples for averaging
#define INVALID_DISTANCE        -1        ///< Error value for invalid readings

/** @} */

// ============================================================================
// OBSTACLE DETECTION THRESHOLDS
// ============================================================================
/** @defgroup ObstacleThresholds Decision Making Distances */
/** @{ */

#define CRITICAL_DISTANCE       15        ///< Distance for emergency stop (cm)
#define WARNING_DISTANCE        30        ///< Distance to start reducing speed (cm)
#define SAFE_DISTANCE           50        ///< Distance for normal speed operation (cm)
#define TURN_DECISION_DISTANCE  40        ///< Distance at which to decide turn direction (cm)
#define MINIMUM_TURN_CLEARANCE  25        ///< Minimum clearance required for safe turning (cm)

/** @} */

// ============================================================================
// SPEED CONTROL PARAMETERS (PWM Values: 0-255)
// ============================================================================
/** @defgroup SpeedControl Motor Speed Management */
/** @{ */

#define SPEED_FULL              255       ///< Full speed (100%)
#define SPEED_CRUISE            200       ///< Normal cruising speed (~78%)
#define SPEED_CAUTIOUS          150       ///< Cautious speed when near obstacle (~59%)
#define SPEED_SLOW              100       ///< Slow speed for final approach (~39%)
#define SPEED_TURTLE            50        ///< Very slow speed (~20%)
#define SPEED_STOP              0         ///< Motor stop

/// Speed adjustment factor per distance (slows down as obstacle approaches)
#define SPEED_ADJUSTMENT_RATE   2         ///< PWM units per additional cm from critical distance

/** @} */

// ============================================================================
// SERVO MOTOR POSITIONS (Degrees)
// ============================================================================
/** @defgroup ServoPositions Sensor Orientation Angles */
/** @{ */

#define SERVO_CENTER            90        ///< Forward facing position
#define SERVO_LEFT              30        ///< Left scan position
#define SERVO_RIGHT             150       ///< Right scan position
#define SERVO_EXTREME_LEFT      0         ///< Maximum left position (for extended scans)
#define SERVO_EXTREME_RIGHT     180       ///< Maximum right position (for extended scans)

/** @} */

// ============================================================================
// TIMING PARAMETERS (Milliseconds)
// ============================================================================
/** @defgroup TimingParameters Control Loop Intervals */
/** @{ */

#define SENSOR_READ_INTERVAL    100       ///< Ultrasonic sensor reading interval (ms)
#define SERVO_SCAN_DELAY        500       ///< Delay for servo to reach position before reading (ms)
#define DECISION_DELAY          200       ///< Delay for decision making after scan (ms)
#define MOTION_LOOP_DELAY       50        ///< Main motion control loop delay (ms)
#define SERIAL_LOG_INTERVAL     1000      ///< Serial monitoring output interval (ms)

/** @} */

// ============================================================================
// MOTION BEHAVIOR PARAMETERS
// ============================================================================
/** @defgroup MotionBehavior Robot Movement Configuration */
/** @{ */

#define REVERSE_DISTANCE        10        ///< Distance to back up when stuck (cm)
#define REVERSE_DURATION        300       ///< Time to reverse in milliseconds (ms)
#define TURN_DURATION           400       ///< Time to rotate in place (ms)

/** @} */

// ============================================================================
// SAFETY AND LIMITS
// ============================================================================
/** @defgroup SafetyLimits System Protection Parameters */
/** @{ */

#define MAX_RUNTIME_MINUTES     60        ///< Maximum continuous runtime before reset
#define MIN_BATTERY_VOLTAGE     7.0       ///< Minimum battery voltage (optional ADC check)
#define WATCHDOG_TIMEOUT        5000      ///< Watchdog reset timeout in milliseconds

/** @} */

// ============================================================================
// COMMUNICATION & DEBUG
// ============================================================================
/** @defgroup CommunicationConfig Serial Port Settings */
/** @{ */

#define SERIAL_BAUD_RATE        9600      ///< Serial communication baud rate
#define ENABLE_DEBUG_LOGS       true      ///< Enable detailed serial logging
#define ENABLE_TEST_MODE        false     ///< Enable test mode with predefined sensor values
#define LOG_LEVEL               2         ///< 0=errors only, 1=warnings, 2=info, 3=debug

/** @} */

// ============================================================================
// TESTING AND CALIBRATION MODES
// ============================================================================
/** @defgroup TestingModes Development and Calibration */
/** @{ */

#define CALIBRATION_MODE_ULTRASONIC  false  ///< Run ultrasonic sensor calibration
#define CALIBRATION_MODE_SERVO       false  ///< Run servo positioning calibration
#define CALIBRATION_MODE_MOTORS      false  ///< Run motor speed calibration
#define PERFORMANCE_TEST_MODE        false  ///< Run performance benchmarks

/** @} */

// ============================================================================
// FEATURE FLAGS
// ============================================================================
/** @defgroup Features Optional Feature Configuration */
/** @{ */

#define ENABLE_SPEED_CONTROL    true      ///< Enable PWM-based speed adjustment
#define ENABLE_SMART_TURNING    true      ///< Enable directional decision making
#define ENABLE_REVERSE_BACKUP   false     ///< Enable reverse + turn when stuck
#define ENABLE_BATTERY_MONITOR  false     ///< Enable battery voltage monitoring
#define ENABLE_PERFORMANCE_LOG  false     ///< Log performance metrics to EEPROM

/** @} */

// ============================================================================
// SYSTEM STATE DEFINITIONS (Do not modify)
// ============================================================================
/** @defgroup SystemStates Robot Operating Modes */
/** @{ */

enum RobotState {
  STATE_STARTUP = 0,
  STATE_MOVING_FORWARD = 1,
  STATE_DETECTING = 2,
  STATE_SCANNING = 3,
  STATE_DECIDING = 4,
  STATE_TURNING = 5,
  STATE_REVERSING = 6,
  STATE_STOPPED = 7,
  STATE_ERROR = 8
};

enum TurnDirection {
  DIR_FORWARD = 0,
  DIR_LEFT = 1,
  DIR_RIGHT = 2
};

/** @} */

#endif // OBSTACLE_BOT_CONFIG_H
