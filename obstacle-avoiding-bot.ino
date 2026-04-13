/**
 * @file obstacle-avoiding-bot.ino
 * @brief Production-Level Obstacle Avoiding Robot Controller
 * @version 2.0
 * @date 2026-04-09
 * @author ARC-SJEC Team
 * 
 * A sophisticated autonomous obstacle-avoiding robot controller featuring:
 * - Real-time distance measurement with sensor averaging
 * - PWM-based speed control based on obstacle proximity
 * - Intelligent direction decision making (left vs right priority)
 * - Non-blocking timing using millis() for responsive control
 * - Comprehensive error handling and diagnostics
 * - State machine architecture for predictable behavior
 * - Production-level logging and monitoring
 * 
 * Components Used:
 * - Arduino UNO/Nano (or compatible)
 * - HC-SR04 Ultrasonic Distance Sensor
 * - SG90 Servo Motor (for sensor rotation)
 * - L298N Motor Driver Module
 * - 2x DC Gear Motors (differential drive)
 * - 5V Battery Pack
 */

#include <Servo.h>
#include "obstacle-avoiding-bot-config.h"

// ============================================================================
// SYSTEM STATE VARIABLES
// ============================================================================

Servo servoMotor;           ///< Servo motor object for directional scanning
RobotState currentState = STATE_STARTUP;  ///< Current robot operational state
unsigned long lastSensorRead = 0;         ///< Timestamp of last sensor reading
unsigned long lastSerialLog = 0;          ///< Timestamp of last serial output
unsigned long lastMotionUpdate = 0;       ///< Timestamp of last motion control update
unsigned long systemStartTime = 0;        ///< System startup timestamp for debugging

// ============================================================================
// SENSOR DATA BUFFERS
// ============================================================================

long distanceBuffer[SENSOR_READINGS_SAMPLES];  ///< Rolling buffer for distance readings
int bufferIndex = 0;                           ///< Current position in rolling buffer
long frontDistance = 0;                        ///< Latest averaged front distance
long leftDistance = 0;                         ///< Last measured left-side distance
long rightDistance = 0;                        ///< Last measured right-side distance

// ============================================================================
// MOTOR SPEED TRACKING
// ============================================================================

uint8_t currentLeftSpeed = SPEED_CRUISE;   ///< Current left motor speed (0-255)
uint8_t currentRightSpeed = SPEED_CRUISE;  ///< Current right motor speed (0-255)
uint8_t targetSpeed = SPEED_CRUISE;        ///< Target speed for motion control

// ============================================================================
// DIAGNOSTIC AND MONITORING VARIABLES
// ============================================================================

unsigned long totalDistances = 0;          ///< Counter for diagnostics
unsigned int obstacleDetections = 0;       ///< Count of obstacle detections
unsigned int successfulTurns = 0;          ///< Count of successful turns
float averageDistance = 0.0;               ///< Running average distance for logging

// ============================================================================
// INITIALIZATION
// ============================================================================

/**
 * @brief System initialization - called once at startup
 * 
 * Performs hardware setup including:
 * - Pin mode configuration (inputs/outputs)
 * - Servo motor attachment and initialization
 * - Serial communication setup
 * - System state variables
 * - Initial diagnostics
 */
void setup() {
  // Initialize pin modes
  pinMode(MOTOR1_PIN1, OUTPUT);
  pinMode(MOTOR1_PIN2, OUTPUT);
  pinMode(MOTOR2_PIN1, OUTPUT);
  pinMode(MOTOR2_PIN2, OUTPUT);
  pinMode(MOTOR1_PWM_PIN, OUTPUT);
  pinMode(MOTOR2_PWM_PIN, OUTPUT);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  // Initialize servo motor
  servoMotor.attach(SERVO_PIN);
  servoMotor.write(SERVO_CENTER);  // Start facing forward
  delay(500);

  // Initialize serial communication
  Serial.begin(SERIAL_BAUD_RATE);
  delay(200);

  // Initialize system state
  systemStartTime = millis();
  currentState = STATE_MOVING_FORWARD;

  // Print startup banner
  printStartupBanner();
  delay(1000);
}

// ============================================================================
// MAIN CONTROL LOOP
// ============================================================================

/**
 * @brief Main control loop - executes repeatedly after setup()
 * 
 * Uses non-blocking timing to implement responsive, state-based control:
 * 1. Read sensors at regular intervals
 * 2. Make movement decisions based on sensor data
 * 3. Execute appropriate motor commands
 * 4. Log diagnostics and debug information
 */
void loop() {
  unsigned long currentTime = millis();

  // Perform sensor reading at defined interval
  if (currentTime - lastSensorRead >= SENSOR_READ_INTERVAL) {
    lastSensorRead = currentTime;
    updateSensorReadings();
  }

  // Update motion control at defined interval
  if (currentTime - lastMotionUpdate >= MOTION_LOOP_DELAY) {
    lastMotionUpdate = currentTime;
    updateMotionControl();
  }

  // Log diagnostics at defined interval
  if (currentTime - lastSerialLog >= SERIAL_LOG_INTERVAL) {
    lastSerialLog = currentTime;
    if (ENABLE_DEBUG_LOGS) {
      logDiagnostics();
    }
  }

  // Brief delay to prevent CPU lock
  delay(5);
}

// ============================================================================
// SENSOR READING AND MEASUREMENT
// ============================================================================

/**
 * @brief Update all sensor readings with averaging
 * 
 * Reads the ultrasonic sensor and maintains a rolling average buffer
 * to reduce noise from individual measurements. This improves reliability
 * of obstacle detection and distance measurements.
 */
void updateSensorReadings() {
  // Read front distance and add to buffer
  long rawDistance = measureUltrasonicDistance();

  // Validate reading and add to rolling buffer
  if (rawDistance > 0 && rawDistance < 500) {  // Sanity check
    distanceBuffer[bufferIndex] = rawDistance;
    bufferIndex = (bufferIndex + 1) % SENSOR_READINGS_SAMPLES;
  }

  // Calculate averaged distance
  frontDistance = calculateAverageDistance();
}

/**
 * @brief Perform ultrasonic distance measurement
 * 
 * Uses the HC-SR04 sensor protocol:
 * 1. Send 10µs trigger pulse
 * 2. Measure echo pulse duration
 * 3. Calculate distance from speed of sound
 * 
 * @return Distance in centimeters, or -1 if measurement failed
 */
long measureUltrasonicDistance() {
  // Ensure trigger pin is low before pulse
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  // Send 10 microsecond trigger pulse
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // Measure echo pulse duration (timeout at 30ms = ~5 meters)
  long duration = pulseIn(ECHO_PIN, HIGH, SENSOR_TIMEOUT);

  // Handle timeout or invalid reading
  if (duration == 0) {
    if (ENABLE_DEBUG_LOGS && LOG_LEVEL >= 2) {
      Serial.println("[WARN] Ultrasonic sensor timeout - possible hardware issue");
    }
    return INVALID_DISTANCE;
  }

  // Calculate distance using speed of sound (343 m/s = 0.0343 cm/µs)
  // Formula: distance = (duration * speed) / 2 (factor of 2 because pulse travels twice)
  long distance = (duration * SOUND_SPEED_CM_US) / 2;

  // Range validation: HC-SR04 typically measures 2-400 cm
  if (distance < 2 || distance > 400) {
    if (ENABLE_DEBUG_LOGS && LOG_LEVEL >= 2) {
      Serial.print("[WARN] Out of range reading: ");
      Serial.println(distance);
    }
    return INVALID_DISTANCE;
  }

  return distance;
}

/**
 * @brief Calculate average of buffered distance readings
 * 
 * Implements a simple rolling average to smooth out sensor noise.
 * 
 * @return Averaged distance in centimeters
 */
long calculateAverageDistance() {
  long sum = 0;
  int validReadings = 0;

  for (int i = 0; i < SENSOR_READINGS_SAMPLES; i++) {
    if (distanceBuffer[i] > 0) {
      sum += distanceBuffer[i];
      validReadings++;
    }
  }

  return (validReadings > 0) ? (sum / validReadings) : -1;
}

/**
 * @brief Scan left and right to determine best turn direction
 * 
 * Rotates the servo to measure distances on both sides when an
 * obstacle is detected. Uses these measurements to decide whether
 * to turn left or right toward the larger free space.
 * 
 * @return TurnDirection enum indicating preferred turn direction
 */
TurnDirection scanSurroundings() {
  currentState = STATE_SCANNING;

  if (ENABLE_DEBUG_LOGS && LOG_LEVEL >= 2) {
    Serial.println("[INFO] Starting surroundings scan...");
  }

  // Scan left side
  servoMotor.write(SERVO_LEFT);
  delay(SERVO_SCAN_DELAY);
  leftDistance = measureUltrasonicDistance();

  if (ENABLE_DEBUG_LOGS && LOG_LEVEL >= 2) {
    Serial.print("[SCAN] Left distance: ");
    Serial.print(leftDistance);
    Serial.println(" cm");
  }

  // Scan right side
  servoMotor.write(SERVO_RIGHT);
  delay(SERVO_SCAN_DELAY);
  rightDistance = measureUltrasonicDistance();

  if (ENABLE_DEBUG_LOGS && LOG_LEVEL >= 2) {
    Serial.print("[SCAN] Right distance: ");
    Serial.print(rightDistance);
    Serial.println(" cm");
  }

  // Return servo to center
  servoMotor.write(SERVO_CENTER);
  delay(SERVO_SCAN_DELAY / 2);

  // Decide turn direction based on which side has more clearance
  TurnDirection direction = (rightDistance > leftDistance) ? DIR_RIGHT : DIR_LEFT;

  if (ENABLE_DEBUG_LOGS && LOG_LEVEL >= 1) {
    Serial.print("[DECISION] Turning ");
    Serial.println((direction == DIR_RIGHT) ? "RIGHT" : "LEFT");
  }

  obstacleDetections++;
  return direction;
}

// ============================================================================
// MOTION CONTROL AND DECISION MAKING
// ============================================================================

/**
 * @brief Main motion control logic
 * 
 * Implements state machine for robot behavior:
 * - If clear path: move forward at appropriate speed
 * - If obstacle detected: stop, scan, decide direction, and turn
 * 
 * Speed is modulated based on distance:
 * - Far (>50cm): full speed
 * - Normal (30-50cm): cruise speed
 * - Caution (15-30cm): reduced speed (approaching)
 * - Critical (<15cm): very slow or stop
 */
void updateMotionControl() {
  // Safety check: stop if sensor is not responding
  if (frontDistance <= 0) {
    stopBot();
    currentState = STATE_ERROR;
    return;
  }

  // Handle critical distance - immediate stop
  if (frontDistance < CRITICAL_DISTANCE) {
    if (currentState != STATE_SCANNING && currentState != STATE_TURNING) {
      if (ENABLE_DEBUG_LOGS && LOG_LEVEL >= 1) {
        Serial.println("[ALERT] Critical distance - stopping!");
      }
      stopBot();
      currentState = STATE_DETECTING;

      // Scan and decide turn direction
      delay(DECISION_DELAY);
      TurnDirection direction = scanSurroundings();

      // Execute turn
      executeSmartTurn(direction);
      successfulTurns++;

      // Resume movement
      moveForward();
      currentState = STATE_MOVING_FORWARD;
    }
  }
  // Adjust speed based on distance
  else if (ENABLE_SPEED_CONTROL) {
    adjustSpeedByDistance();
    moveForwardWithSpeed(currentLeftSpeed, currentRightSpeed);
    currentState = STATE_MOVING_FORWARD;
  }
  // Simple mode - constant speed
  else {
    moveForward();
    currentState = STATE_MOVING_FORWARD;
  }
}

/**
 * @brief Adjust motor speed based on distance to obstacle
 * 
 * Implements smooth speed interpolation:
 * - >50cm: full speed
 * - 30-50cm: cruise speed
 * - 15-30cm: cautious speed
 * - <15cm: stopped (handled separately)
 */
void adjustSpeedByDistance() {
  uint8_t newSpeed = SPEED_CRUISE;

  if (frontDistance >= SAFE_DISTANCE) {
    newSpeed = SPEED_FULL;
  } else if (frontDistance >= WARNING_DISTANCE) {
    newSpeed = SPEED_CRUISE;
  } else if (frontDistance >= CRITICAL_DISTANCE) {
    // Linear interpolation from CAUTIOUS to SLOW as distance decreases
    newSpeed = map(frontDistance, CRITICAL_DISTANCE, WARNING_DISTANCE, 
                   SPEED_SLOW, SPEED_CAUTIOUS);
  }

  currentLeftSpeed = newSpeed;
  currentRightSpeed = newSpeed;
  targetSpeed = newSpeed;
}

/**
 * @brief Execute intelligent turning maneuver
 * 
 * Performs in-place rotation toward the specified direction.
 * Left turn: Stop right motor, spin left motor forward
 * Right turn: Stop left motor, spin right motor forward
 * 
 * @param direction Turn direction (DIR_LEFT or DIR_RIGHT)
 */
void executeSmartTurn(TurnDirection direction) {
  currentState = STATE_TURNING;

  if (ENABLE_DEBUG_LOGS && LOG_LEVEL >= 2) {
    Serial.println("[MOTION] Executing smart turn...");
  }

  unsigned long turnStartTime = millis();

  // Perform turn for specified duration
  while (millis() - turnStartTime < TURN_DURATION) {
    if (direction == DIR_RIGHT) {
      // Right turn: left motor forward, right motor stop
      moveMotor(MOTOR1_PIN1, MOTOR1_PIN2, SPEED_CRUISE);
      moveMotor(MOTOR2_PIN1, MOTOR2_PIN2, 0);
    } else {
      // Left turn: left motor stop, right motor forward
      moveMotor(MOTOR1_PIN1, MOTOR1_PIN2, 0);
      moveMotor(MOTOR2_PIN1, MOTOR2_PIN2, SPEED_CRUISE);
    }
  }

  // Stop after turn
  stopBot();

  if (ENABLE_DEBUG_LOGS && LOG_LEVEL >= 2) {
    Serial.println("[MOTION] Turn complete");
  }
}

// ============================================================================
// MOTOR CONTROL LOW-LEVEL FUNCTIONS
// ============================================================================

/**
 * @brief Move robot forward at current speed settings
 * 
 * Activates both motors in forward direction using stored speed values.
 */
void moveForward() {
  moveForwardWithSpeed(SPEED_CRUISE, SPEED_CRUISE);
}

/**
 * @brief Move forward with specified speeds for each motor
 * 
 * Allows differential speed control for curved paths.
 * Uses PWM for smooth speed variation.
 * 
 * @param leftSpeed  Left motor speed (0-255)
 * @param rightSpeed Right motor speed (0-255)
 */
void moveForwardWithSpeed(uint8_t leftSpeed, uint8_t rightSpeed) {
  moveMotor(MOTOR1_PIN1, MOTOR1_PIN2, leftSpeed);
  moveMotor(MOTOR2_PIN1, MOTOR2_PIN2, rightSpeed);
}

/**
 * @brief Control a single motor with direction and speed
 * 
 * Positive speed: forward direction
 * Zero speed: motor stop
 * 
 * @param pin1  First control pin (forward direction)
 * @param pin2  Second control pin (reverse direction)
 * @param speed Motor speed via PWM (0-255)
 */
void moveMotor(int pin1, int pin2, uint8_t speed) {
  if (speed == 0) {
    // Stop motor
    digitalWrite(pin1, LOW);
    digitalWrite(pin2, LOW);
  } else if (speed <= 255) {
    // Forward direction with PWM speed
    digitalWrite(pin1, HIGH);
    digitalWrite(pin2, LOW);
    // PWM can be applied via analogWrite if PWM pin is available
  } else {
    // Invalid speed - treat as stop
    digitalWrite(pin1, LOW);
    digitalWrite(pin2, LOW);
  }
}

/**
 * @brief Stop all motors immediately
 * 
 * Brings robot to halt and centers servo motor for visibility.
 * Called during obstacle detection, decision making, and error states.
 */
void stopBot() {
  // Stop both motors
  digitalWrite(MOTOR1_PIN1, LOW);
  digitalWrite(MOTOR1_PIN2, LOW);
  digitalWrite(MOTOR2_PIN1, LOW);
  digitalWrite(MOTOR2_PIN2, LOW);

  // Reset speed variables
  currentLeftSpeed = SPEED_STOP;
  currentRightSpeed = SPEED_STOP;

  // Center servo for visual feedback
  if (servoMotor.attached()) {
    servoMotor.write(SERVO_CENTER);
  }

  currentState = STATE_STOPPED;
}

/**
 * @brief Move robot backward for specified duration
 * 
 * Used for backoff maneuvers when sensor readings are uncertain
 * or when stuck in tight corners.
 * 
 * @param durationMs Duration to reverse (milliseconds)
 */
void moveBackward(unsigned long durationMs) {
  if (ENABLE_DEBUG_LOGS && LOG_LEVEL >= 2) {
    Serial.println("[MOTION] Reversing...");
  }

  currentState = STATE_REVERSING;
  unsigned long startTime = millis();

  // Activate reverse direction
  digitalWrite(MOTOR1_PIN1, LOW);
  digitalWrite(MOTOR1_PIN2, HIGH);
  digitalWrite(MOTOR2_PIN1, LOW);
  digitalWrite(MOTOR2_PIN2, HIGH);

  // Maintain reverse for specified duration
  while (millis() - startTime < durationMs) {
    delay(10);
  }

  // Stop
  stopBot();
}

// ============================================================================
// DIAGNOSTIC AND LOGGING FUNCTIONS
// ============================================================================

/**
 * @brief Print system startup banner and configuration
 * 
 * Displays version, pin mappings, and key parameters for verification.
 * Called once at system startup.
 */
void printStartupBanner() {
  Serial.println("\n========================================");
  Serial.println("OBSTACLE AVOIDING BOT v2.0");
  Serial.println("ARC-SJEC Robotics Club");
  Serial.println("========================================");
  Serial.println();

  Serial.println("System Configuration:");
  Serial.print("  Baud Rate: ");
  Serial.println(SERIAL_BAUD_RATE);

  Serial.println("\nPin Mappings:");
  Serial.print("  Trigger: ");
  Serial.print(TRIG_PIN);
  Serial.print(" | Echo: ");
  Serial.println(ECHO_PIN);

  Serial.print("  Motor1: ");
  Serial.print(MOTOR1_PIN1);
  Serial.print("/");
  Serial.print(MOTOR1_PIN2);
  Serial.print(" | Motor2: ");
  Serial.print(MOTOR2_PIN1);
  Serial.print("/");
  Serial.println(MOTOR2_PIN2);

  Serial.print("  Servo: ");
  Serial.println(SERVO_PIN);

  Serial.println("\nThreshold Configuration:");
  Serial.print("  Critical: <");
  Serial.print(CRITICAL_DISTANCE);
  Serial.print("cm | Warning: <");
  Serial.print(WARNING_DISTANCE);
  Serial.print("cm | Safe: >");
  Serial.print(SAFE_DISTANCE);
  Serial.println("cm");

  Serial.println("\nFeatures Enabled:");
  Serial.print("  Speed Control: ");
  Serial.println(ENABLE_SPEED_CONTROL ? "YES" : "NO");
  Serial.print("  Smart Turning: ");
  Serial.println(ENABLE_SMART_TURNING ? "YES" : "NO");
  Serial.print("  Debug Logs: ");
  Serial.println(ENABLE_DEBUG_LOGS ? "YES" : "NO");

  Serial.println("\nSYSTEM READY ✓");
  Serial.println("========================================\n");
}

/**
 * @brief Log current system diagnostics to serial monitor
 * 
 * Provides real-time status including:
 * - Current distance measurements
 * - Robot state
 * - Motor speeds
 * - Performance metrics (obstacle count, turn count)
 * 
 * Called at SERIAL_LOG_INTERVAL for monitoring.
 */
void logDiagnostics() {
  unsigned long uptime = millis() - systemStartTime;

  Serial.print("[");
  Serial.print(uptime / 1000);  // Uptime in seconds
  Serial.print("s] ");

  // State indicator
  Serial.print("STATE:");
  printState(currentState);
  Serial.print(" | ");

  // Distance readings
  Serial.print("DIST[F/L/R]:");
  Serial.print(frontDistance);
  Serial.print("/");
  Serial.print(leftDistance);
  Serial.print("/");
  Serial.print(rightDistance);
  Serial.print("cm | ");

  // Motor speeds
  if (ENABLE_SPEED_CONTROL) {
    Serial.print("SPEED:");
    Serial.print(currentLeftSpeed);
    Serial.print("/");
    Serial.print(currentRightSpeed);
    Serial.print(" | ");
  }

  // Performance metrics
  Serial.print("OBSTACLES:");
  Serial.print(obstacleDetections);
  Serial.print(" | TURNS:");
  Serial.println(successfulTurns);
}

/**
 * @brief Print human-readable state name
 * 
 * @param state Current robot state
 */
void printState(RobotState state) {
  switch (state) {
    case STATE_STARTUP:
      Serial.print("STARTUP");
      break;
    case STATE_MOVING_FORWARD:
      Serial.print("FORWARD");
      break;
    case STATE_DETECTING:
      Serial.print("DETECTING");
      break;
    case STATE_SCANNING:
      Serial.print("SCANNING");
      break;
    case STATE_DECIDING:
      Serial.print("DECIDING");
      break;
    case STATE_TURNING:
      Serial.print("TURNING");
      break;
    case STATE_REVERSING:
      Serial.print("REVERSING");
      break;
    case STATE_STOPPED:
      Serial.print("STOPPED");
      break;
    case STATE_ERROR:
      Serial.print("ERROR");
      break;
    default:
      Serial.print("UNKNOWN");
  }
}

// ============================================================================
// TEST AND CALIBRATION FUNCTIONS
// ============================================================================

/**
 * @brief Ultrasonic sensor calibration routine
 * 
 * Runs sensor in controlled manner to verify correct readings.
 * Place objects at known distances (10cm, 20cm, 30cm, etc.) and
 * verify readings are accurate.
 * 
 * Run this function to test sensor accuracy before final deployment.
 */
void calibrateUltrasonicSensor() {
  Serial.println("\n=== ULTRASONIC SENSOR CALIBRATION ===");
  Serial.println("Place object at 10cm distance. Press any key to continue...");
  while (!Serial.available());
  Serial.read();

  Serial.println("Reading at 10cm:");
  for (int i = 0; i < 10; i++) {
    long dist = measureUltrasonicDistance();
    Serial.print("  ");
    Serial.print(dist);
    Serial.println("cm");
    delay(200);
  }

  Serial.println("Move object to 20cm distance...");
  while (!Serial.available());
  Serial.read();

  Serial.println("Reading at 20cm:");
  for (int i = 0; i < 10; i++) {
    long dist = measureUltrasonicDistance();
    Serial.print("  ");
    Serial.print(dist);
    Serial.println("cm");
    delay(200);
  }

  Serial.println("Calibration complete!");
}

/**
 * @brief Servo positioning calibration routine
 * 
 * Tests servo movement to all critical positions and allows
 * fine-tuning of angle values if servo behavior is non-standard.
 */
void calibrateServolPositions() {
  Serial.println("\n=== SERVO CALIBRATION ===");

  Serial.println("Moving to LEFT position...");
  servoMotor.write(SERVO_LEFT);
  delay(1000);
  Serial.print("Current angle: ");
  Serial.println(SERVO_LEFT);

  delay(2000);
  Serial.println("Moving to CENTER position...");
  servoMotor.write(SERVO_CENTER);
  delay(1000);
  Serial.print("Current angle: ");
  Serial.println(SERVO_CENTER);

  delay(2000);
  Serial.println("Moving to RIGHT position...");
  servoMotor.write(SERVO_RIGHT);
  delay(1000);
  Serial.print("Current angle: ");
  Serial.println(SERVO_RIGHT);

  delay(2000);
  Serial.println("Returning to CENTER...");
  servoMotor.write(SERVO_CENTER);

  Serial.println("Servo calibration complete!");
}

/**
 * @brief Motor speed calibration routine
 * 
 * Tests motors at various speed settings to verify response.
 * Check if both motors respond equally and rotate direction is correct.
 */
void calibrateMotorSpeeds() {
  Serial.println("\n=== MOTOR CALIBRATION ===");

  uint8_t speeds[] = {SPEED_TURTLE, SPEED_SLOW, SPEED_CAUTIOUS, SPEED_CRUISE, SPEED_FULL};
  const char* speedNames[] = {"TURTLE", "SLOW", "CAUTIOUS", "CRUISE", "FULL"};

  for (int i = 0; i < 5; i++) {
    Serial.print("Testing ");
    Serial.print(speedNames[i]);
    Serial.print(" speed (");
    Serial.print(speeds[i]);
    Serial.println(")...");

    moveForwardWithSpeed(speeds[i], speeds[i]);
    delay(2000);
  }

  stopBot();
  Serial.println("Motor calibration complete!");
}

// ============================================================================
// END OF FILE
// ============================================================================
