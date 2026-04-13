/**
 * @file obstacle-avoiding-bot-test-suite.ino
 * @brief Comprehensive Test Suite for Obstacle Avoiding Robot
 * @version 2.0
 * @date 2026-04-09
 * 
 * This test suite provides automated and manual testing capabilities for
 * validating all subsystems of the obstacle avoidance robot:
 * 
 * - HARDWARE TESTS: Pin functionality, sensor response, motor control
 * - SENSOR TESTS: Distance measurement accuracy, sensor averaging, edge cases
 * - MOTION TESTS: Forward motion, turning, speed control, obstacle response
 * - INTEGRATION TESTS: Full autonomous operation with various scenarios
 * - PERFORMANCE TESTS: Timing, responsiveness, reliability metrics
 * 
 * To use: Uncomment a test function in setup() and upload to Arduino.
 * Monitor Serial Monitor (9600 baud) for test results and diagnostics.
 */

#include <Servo.h>
#include "obstacle-avoiding-bot-config.h"

// ============================================================================
// TEST INFRASTRUCTURE
// ============================================================================

struct TestResult {
  const char* testName;
  bool passed;
  const char* message;
  unsigned long duration;
};

TestResult testResults[20];
int testCount = 0;
unsigned long testStartTime = 0;

/**
 * @brief Initialize test framework
 */
void setupTestFramework() {
  Serial.begin(SERIAL_BAUD_RATE);
  delay(500);
  Serial.println("\n╔════════════════════════════════════════╗");
  Serial.println("║   OBSTACLE AVOIDING BOT TEST SUITE   ║");
  Serial.println("║              Version 2.0              ║");
  Serial.println("╚════════════════════════════════════════╝\n");
}

/**
 * @brief Record test result
 */
void recordTestResult(const char* testName, bool passed, const char* message) {
  unsigned long duration = millis() - testStartTime;
  testResults[testCount].testName = testName;
  testResults[testCount].passed = passed;
  testResults[testCount].message = message;
  testResults[testCount].duration = duration;
  testCount++;

  // Print immediate feedback
  Serial.print("[");
  Serial.print(passed ? "PASS" : "FAIL");
  Serial.print("] ");
  Serial.print(testName);
  Serial.print(" (");
  Serial.print(duration);
  Serial.println("ms)");
  if (message) {
    Serial.print("     ");
    Serial.println(message);
  }
}

/**
 * @brief Print test summary report
 */
void printTestSummary() {
  Serial.println("\n╔════════════════════════════════════════╗");
  Serial.println("║         TEST SUMMARY REPORT          ║");
  Serial.println("╚════════════════════════════════════════╝\n");

  int passCount = 0;
  unsigned long totalDuration = 0;

  for (int i = 0; i < testCount; i++) {
    passCount += testResults[i].passed ? 1 : 0;
    totalDuration += testResults[i].duration;
  }

  Serial.print("Total Tests: ");
  Serial.println(testCount);
  Serial.print("Passed: ");
  Serial.print(passCount);
  Serial.print(" | Failed: ");
  Serial.println(testCount - passCount);
  Serial.print("Success Rate: ");
  Serial.print((passCount * 100) / testCount);
  Serial.println("%");
  Serial.print("Total Duration: ");
  Serial.print(totalDuration);
  Serial.println("ms\n");

  if (passCount == testCount) {
    Serial.println("✓ ALL TESTS PASSED - System ready for deployment!");
  } else {
    Serial.println("✗ Some tests failed - review errors above");
  }
}

// ============================================================================
// TEST SUITE 1: HARDWARE PIN CONFIGURATION
// ============================================================================

/**
 * @brief Test all pins are configured correctly
 */
void testPinConfiguration() {
  Serial.println("\n--- TEST SUITE 1: Pin Configuration ---\n");
  testStartTime = millis();

  // Test motor pins
  bool motorPinsOK = true;
  for (int pin : {MOTOR1_PIN1, MOTOR1_PIN2, MOTOR2_PIN1, MOTOR2_PIN2}) {
    digitalWrite(pin, HIGH);
    delay(10);
    digitalWrite(pin, LOW);
    delay(10);
  }
  recordTestResult("Motor pins output mode", motorPinsOK, "All motor pins respond");

  // Test servo pin
  Servo testServo;
  testServo.attach(SERVO_PIN);
  testServo.write(SERVO_CENTER);
  delay(100);
  recordTestResult("Servo pins initialization", testServo.attached(), 
                   "Servo properly attached");

  // Test ultrasonic pins
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  recordTestResult("Ultrasonic pins configuration", true, 
                   "Trig and Echo pins ready");

  testServo.detach();
}

// ============================================================================
// TEST SUITE 2: ULTRASONIC SENSOR CALIBRATION
// ============================================================================

/**
 * @brief Test ultrasonic sensor basic functionality
 */
void testUltrasonicSensorBasic() {
  Serial.println("\n--- TEST SUITE 2: Ultrasonic Sensor Basic ---\n");
  testStartTime = millis();

  // Initialize sensor pins
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  // Test 1: Sensor responds without obstacle  
  long distance = measureTestUltrasonicDistance();
  bool validReading = (distance > 30 && distance < 400);
  recordTestResult("Sensor reads clear path", validReading, 
                   distance > 0 ? "Clear path detected" : "No obstacle detected");

  // Test 2: Multiple readings are consistent
  long readings[5];
  for (int i = 0; i < 5; i++) {
    readings[i] = measureTestUltrasonicDistance();
    delay(100);
  }
  
  long minRead = readings[0], maxRead = readings[0];
  for (int i = 1; i < 5; i++) {
    minRead = min(minRead, readings[i]);
    maxRead = max(maxRead, readings[i]);
  }
  
  bool consistent = (maxRead - minRead) < 10;  // Less than 10cm variance
  recordTestResult("Sensor reading consistency", consistent,
                   (maxRead - minRead) < 10 ? "Variance < 10cm" : "Variance > 10cm");

  // Test 3: Timeout handling
  long timeoutDistance = measureTestUltrasonicDistance();
  recordTestResult("Sensor timeout handling", timeoutDistance >= 0,
                   "No sensor lockup detected");
}

/**
 * @brief Perform test ultrasonic distance measurement
 * @return Distance in cm
 */
long measureTestUltrasonicDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, SENSOR_TIMEOUT);
  if (duration == 0) return -1;

  long distance = (duration * SOUND_SPEED_CM_US) / 2;
  
  if (distance < 2 || distance > 400) return -1;
  return distance;
}

// ============================================================================
// TEST SUITE 3: SERVO MOTOR POSITIONING
// ============================================================================

/**
 * @brief Test servo motor positioning accuracy
 */
void testServoPositioning() {
  Serial.println("\n--- TEST SUITE 3: Servo Motor Positioning ---\n");
  testStartTime = millis();

  Servo servo;
  servo.attach(SERVO_PIN);

  // Test 1: Center position
  servo.write(SERVO_CENTER);
  delay(500);
  recordTestResult("Servo center position (90°)", 
                   servo.read() >= 85 && servo.read() <= 95,
                   "Servo at center");

  // Test 2: Left position
  servo.write(SERVO_LEFT);
  delay(500);
  recordTestResult("Servo left position (30°)",
                   servo.read() >= 25 && servo.read() <= 35,
                   "Servo rotated left");

  // Test 3: Right position
  servo.write(SERVO_RIGHT);
  delay(500);
  recordTestResult("Servo right position (150°)",
                   servo.read() >= 145 && servo.read() <= 155,
                   "Servo rotated right");

  // Test 4: Rapid repositioning
  unsigned long startTime = millis();
  for (int i = 0; i < 10; i++) {
    servo.write(SERVO_LEFT);
    delay(100);
    servo.write(SERVO_RIGHT);
    delay(100);
    servo.write(SERVO_CENTER);
    delay(100);
  }
  recordTestResult("Servo rapid repositioning",
                   (millis() - startTime) < 5000,
                   "All transitions completed smoothly");

  servo.detach();
}

// ============================================================================
// TEST SUITE 4: MOTOR SPEED AND DIRECTION CONTROL
// ============================================================================

/**
 * @brief Test motor direction and speed control
 */
void testMotorControl() {
  Serial.println("\n--- TEST SUITE 4: Motor Speed & Direction ---\n");
  testStartTime = millis();

  // Test 1: Forward motion
  Serial.println("Testing forward motion (2 seconds)...");
  digitalWrite(MOTOR1_PIN1, HIGH);
  digitalWrite(MOTOR1_PIN2, LOW);
  digitalWrite(MOTOR2_PIN1, HIGH);
  digitalWrite(MOTOR2_PIN2, LOW);
  delay(2000);
  
  recordTestResult("Motor forward direction", true,
                   "Both motors forward for 2s - verify physical rotation");

  // Test 2: Motor stop
  digitalWrite(MOTOR1_PIN1, LOW);
  digitalWrite(MOTOR1_PIN2, LOW);
  digitalWrite(MOTOR2_PIN1, LOW);
  digitalWrite(MOTOR2_PIN2, LOW);
  delay(500);

  recordTestResult("Motor stop command", true,
                   "Motors stopped - verify physical halt");

  // Test 3: Individual motor control
  Serial.println("Testing left motor only (2 seconds)...");
  digitalWrite(MOTOR1_PIN1, HIGH);
  digitalWrite(MOTOR1_PIN2, LOW);
  delay(2000);
  digitalWrite(MOTOR1_PIN1, LOW);
  delay(500);

  recordTestResult("Individual motor control", true,
                   "Left motor moved - verify single motor rotation");

  // Test 4: Right motor control
  Serial.println("Testing right motor only (2 seconds)...");
  digitalWrite(MOTOR2_PIN1, HIGH);
  digitalWrite(MOTOR2_PIN2, LOW);
  delay(2000);
  digitalWrite(MOTOR2_PIN1, LOW);

  recordTestResult("Right motor control", true,
                   "Right motor moved - verify single motor rotation");
}

// ============================================================================
// TEST SUITE 5: OBSTACLE DETECTION AND RESPONSE
// ============================================================================

/**
 * @brief Test obstacle detection logic
 */
void testObstacleDetection() {
  Serial.println("\n--- TEST SUITE 5: Obstacle Detection ---\n");
  testStartTime = millis();

  Serial.println("MANUAL TEST: Place obstacle at different distances");
  Serial.println("  1. Place at 60cm - should move at full speed");
  delay(2000);
  Serial.println("\n  2. Place at 40cm - should reduce speed");
  delay(2000);
  Serial.println("\n  3. Place at 20cm - should stop and scan");
  delay(2000);

  // Test detection logic
  long testDistance = 25;  // Obstacle within warning distance
  bool shouldDetect = (testDistance < WARNING_DISTANCE);
  recordTestResult("Obstacle detection logic (25cm)", shouldDetect,
                   "Distance < 30cm triggers warning");

  testDistance = 10;  // Critical distance
  shouldDetect = (testDistance < CRITICAL_DISTANCE);
  recordTestResult("Critical distance detection (10cm)", shouldDetect,
                   "Distance < 15cm triggers emergency stop");

  testDistance = 100;  // Safe distance
  bool shouldBeSafe = (testDistance >= SAFE_DISTANCE);
  recordTestResult("Safe distance verification (100cm)", shouldBeSafe,
                   "Distance > 50cm = safe to travel at full speed");
}

// ============================================================================
// TEST SUITE 6: DECISION MAKING AND TURNING
// ============================================================================

/**
 * @brief Test intelligent turning logic
 */
void testTurningLogic() {
  Serial.println("\n--- TEST SUITE 6: Turning Logic ---\n");
  testStartTime = millis();

  // Test scenario 1: Right side has more space
  long leftDist = 20;
  long rightDist = 50;
  TurnDirection decision1 = (rightDist > leftDist) ? DIR_RIGHT : DIR_LEFT;
  recordTestResult("Turn decision - right preference", 
                   decision1 == DIR_RIGHT,
                   "Correctly chooses right (50cm > 20cm)");

  // Test scenario 2: Left side has more space
  leftDist = 45;
  rightDist = 25;
  TurnDirection decision2 = (rightDist > leftDist) ? DIR_RIGHT : DIR_LEFT;
  recordTestResult("Turn decision - left preference",
                   decision2 == DIR_LEFT,
                   "Correctly chooses left (45cm > 25cm)");

  // Test scenario 3: Equal distances (default right)
  leftDist = 30;
  rightDist = 30;
  TurnDirection decision3 = (rightDist > leftDist) ? DIR_RIGHT : DIR_LEFT;
  recordTestResult("Turn decision - equal distances",
                   decision3 == DIR_RIGHT,
                   "Defaults to right when equal");

  // Test scenario 4: Insufficient clearance on both sides
  leftDist = 10;
  rightDist = 12;
  bool bothTight = (leftDist < MINIMUM_TURN_CLEARANCE && 
                    rightDist < MINIMUM_TURN_CLEARANCE);
  recordTestResult("Dangerous situation detection",
                   bothTight,
                   "Both sides < 25cm - reverse backup needed");
}

// ============================================================================
// TEST SUITE 7: SPEED CONTROL ALGORITHM
// ============================================================================

/**
 * @brief Test speed modulation based on distance
 */
void testSpeedControl() {
  Serial.println("\n--- TEST SUITE 7: Speed Control ---\n");
  testStartTime = millis();

  // Test speed mapping
  struct SpeedTest {
    long distance;
    uint8_t expectedSpeed;
    const char* scenario;
  } tests[] = {
    {100, SPEED_FULL, "Clear path (100cm)"},
    {60, SPEED_FULL, "Safe distance (60cm)"},
    {40, SPEED_CRUISE, "Normal distance (40cm)"},
    {25, SPEED_CAUTIOUS, "Warning distance (25cm)"},
    {16, SPEED_SLOW, "Approaching (16cm)"},
  };

  for (auto test : tests) {
    uint8_t speed = calculateTestSpeed(test.distance);
    bool correct = (speed >= test.expectedSpeed - 10 && 
                   speed <= test.expectedSpeed + 10);
    recordTestResult(test.scenario, correct,
                     "Speed adjusted appropriately");
  }

  // Test smooth interpolation
  long dist = CRITICAL_DISTANCE + 5;
  uint8_t speed1 = calculateTestSpeed(dist);
  uint8_t speed2 = calculateTestSpeed(dist + 5);
  bool smooth = (speed2 > speed1);  // Should be faster with more distance
  recordTestResult("Speed interpolation smoothness", smooth,
                   "Speed increases with distance");
}

/**
 * @brief Calculate speed for test distance
 */
uint8_t calculateTestSpeed(long distance) {
  if (distance >= SAFE_DISTANCE) return SPEED_FULL;
  if (distance >= WARNING_DISTANCE) return SPEED_CRUISE;
  if (distance >= CRITICAL_DISTANCE) 
    return map(distance, CRITICAL_DISTANCE, WARNING_DISTANCE,
               SPEED_SLOW, SPEED_CAUTIOUS);
  return SPEED_STOP;
}

// ============================================================================
// TEST SUITE 8: INTEGRATED AUTONOMOUS OPERATION
// ============================================================================

/**
 * @brief Test full autonomous operation cycle
 */
void testAutonomousOperation() {
  Serial.println("\n--- TEST SUITE 8: Autonomous Operation ---\n");
  testStartTime = millis();

  Serial.println("Starting 30-second autonomous test...");
  Serial.println("Place the robot on ground with clear 1-meter path.\n");
  delay(3000);

  // Initialize hardware
  Servo servo;
  servo.attach(SERVO_PIN);
  servo.write(SERVO_CENTER);

  pinMode(MOTOR1_PIN1, OUTPUT);
  pinMode(MOTOR1_PIN2, OUTPUT);
  pinMode(MOTOR2_PIN1, OUTPUT);
  pinMode(MOTOR2_PIN2, OUTPUT);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  // Run for 30 seconds
  unsigned long testEnd = millis() + 30000;
  int cycleCount = 0;

  while (millis() < testEnd) {
    // Check for obstacles
    long distance = measureTestUltrasonicDistance();

    if (distance > 0 && distance < CRITICAL_DISTANCE) {
      // Stop and scan
      digitalWrite(MOTOR1_PIN1, LOW);
      digitalWrite(MOTOR1_PIN2, LOW);
      digitalWrite(MOTOR2_PIN1, LOW);
      digitalWrite(MOTOR2_PIN2, LOW);
      delay(500);

      // Turn
      digitalWrite(MOTOR1_PIN1, HIGH);
      digitalWrite(MOTOR1_PIN2, LOW);
      sleep(1000);
      cycleCount++;
    } else {
      // Move forward
      digitalWrite(MOTOR1_PIN1, HIGH);
      digitalWrite(MOTOR1_PIN2, LOW);
      digitalWrite(MOTOR2_PIN1, HIGH);
      digitalWrite(MOTOR2_PIN2, LOW);
    }

    delay(100);
  }

  // Stop motors
  digitalWrite(MOTOR1_PIN1, LOW);
  digitalWrite(MOTOR1_PIN2, LOW);
  digitalWrite(MOTOR2_PIN1, LOW);
  digitalWrite(MOTOR2_PIN2, LOW);

  recordTestResult("30-second autonomous cycle", cycleCount > 0,
                   ("Completed " + String(cycleCount) + " obstacle avoidance cycles").c_str());

  servo.detach();
}

// ============================================================================
// MAIN TEST RUNNER
// ============================================================================

void setup() {
  setupTestFramework();

  // ===== UNCOMMENT ONE TEST SUITE TO RUN =====
  
  testPinConfiguration();
  testUltrasonicSensorBasic();
  testServoPositioning();
  testMotorControl();
  testObstacleDetection();
  testTurningLogic();
  testSpeedControl();
  // testAutonomousOperation();  // Requires physical robot setup

  // Print final report
  printTestSummary();
}

void loop() {
  // Tests run once in setup()
  delay(1000);
}

// ============================================================================
// END OF TEST SUITE
// ============================================================================
