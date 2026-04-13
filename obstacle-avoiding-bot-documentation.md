# ARC SJEC - Obstacle Avoiding Bot (Ultrasonic + Servo)
## Project Documentation

---

## 1. Project Title Page

| Field | Details |
|---|---|
| **Project Title** | Autonomous Obstacle Avoiding Robot |
| **Developed By** | Members of ARC-SJEC |
| **Club** | Automation and Robotics Club (ARC-SJEC) |
| **Institution** | St. Joseph Engineering College (SJEC), Mangaluru |
| **Department** | Electronics / Robotics |
| **Year** | 2025-2026 |

---

## 2. Abstract

This project implements an autonomous obstacle avoiding robot using an ultrasonic distance sensor, a servo motor, and a dual-motor drive setup controlled by an Arduino-compatible board. The bot continuously moves forward, detects obstacles in front, stops when an object is near, and scans left and right directions by rotating the ultrasonic sensor using a servo.

The design demonstrates practical real-time sensing and navigation behavior for beginner robotics applications. It provides a simple base for autonomous ground robots used in education, line-of-sight navigation studies, and indoor prototype exploration.

---

## 3. Problem Statement

Manual robotic platforms are limited in autonomous capability and require constant operator intervention. For basic mobile robotics, a system is needed that can:

- Move independently in a dynamic environment.
- Detect nearby obstacles in real time.
- Perform simple directional scanning before proceeding.
- Use low-cost, commonly available components.

This project addresses these needs by implementing a compact autonomous obstacle detection and response mechanism.

---

## 4. Objectives

1. Build a self-moving robot that continuously drives forward.
2. Detect front obstacles using an ultrasonic sensor.
3. Stop safely when obstacle distance falls below threshold.
4. Rotate sensor through servo to scan left and right distances.
5. Resume movement after scan cycle.
6. Provide serial debug output for observed distances.

---

## 5. System Overview

```
┌──────────────────────────────────────────────────────────────────┐
│                             INPUTS                               │
│  ┌───────────────────────────┐   ┌─────────────────────────────┐ │
│  │ Ultrasonic Sensor (HC-SR04)│   │ Servo Positioning           │ │
│  │ Front distance measurement │   │ 0° / 90° / 180° scan angles│ │
│  └──────────────┬────────────┘   └─────────────┬───────────────┘ │
└─────────────────┼────────────────────────────────┼─────────────────┘
                  │                                │
                  └────────────────┬───────────────┘
                                   ▼
┌──────────────────────────────────────────────────────────────────┐
│                     CONTROLLER / LOGIC                           │
│                     Arduino Robot Firmware                        │
│                                                                  │
│  - Move forward                                                   │
│  - Detect obstacle (< threshold)                                 │
│  - Stop and scan left/right                                      │
│  - Return sensor to center and continue                          │
└────────────────────────────────┬─────────────────────────────────┘
                                 │
                                 ▼
┌──────────────────────────────────────────────────────────────────┐
│                              OUTPUT                              │
│                    Dual DC motor drive commands                  │
│                 (Forward / Stop / Continue motion)               │
└──────────────────────────────────────────────────────────────────┘
```

| Layer | Components |
|---|---|
| Input | Ultrasonic echo timing, servo scan positions |
| Controller | Arduino-based navigation logic |
| Output | Motor direction pins (left and right motors) |
| Feedback | Serial distance print logs |

---

## 6. Components Used

### 6.1 Hardware

| # | Component | Quantity | Purpose |
|---|---|---:|---|
| 1 | Arduino board (UNO/Nano compatible) | 1 | Main controller |
| 2 | Ultrasonic Sensor (HC-SR04 class) | 1 | Distance measurement |
| 3 | Servo Motor (SG90 class) | 1 | Sensor direction scanning |
| 4 | DC Gear Motors | 2 | Robot propulsion |
| 5 | Motor Driver Module (L298N/L293D class) | 1 | Motor direction control |
| 6 | Chassis + wheels + caster | 1 set | Robot platform |
| 7 | Battery pack and wiring | 1 set | Power system |

### 6.2 Software

| # | Library | Purpose |
|---|---|---|
| 1 | `Servo.h` | Servo control interface |
| 2 | Arduino core functions | GPIO control, timing, serial debug |

---

## 7. Hardware Setup

### 7.1 Pin Mapping (as in firmware)

| Signal | Pin | Function |
|---|---|---|
| `trigPin` | D9 | Ultrasonic trigger |
| `echoPin` | D10 | Ultrasonic echo input |
| `motor1Pin1` | D2 | Motor 1 direction control 1 |
| `motor1Pin2` | D3 | Motor 1 direction control 2 |
| `motor2Pin1` | D4 | Motor 2 direction control 1 |
| `motor2Pin2` | D5 | Motor 2 direction control 2 |
| `servoPin` | D6 | Servo PWM control |

### 7.2 Motion Behavior Mapping

- Forward motion:
  - Motor1: `HIGH/LOW`
  - Motor2: `HIGH/LOW`
- Stop motion:
  - All motor pins `LOW`
- Sensor scan:
  - Left at `0°`
  - Center at `90°`
  - Right at `180°`

---

## 8. Software / Code Structure

### 8.1 Core Functions

| Function | Description |
|---|---|
| `setup()` | Initializes motor pins, servo, ultrasonic pins, and serial port |
| `loop()` | Runs forward motion and triggers obstacle handling logic |
| `moveForward()` | Drives both motors in forward direction |
| `stopBot()` | Stops motors and centers servo |
| `detectObstacle()` | Measures front distance and checks threshold (`< 20 cm`) |
| `checkLeftRightObstacle()` | Rotates servo left/right and captures distances |
| `measureDistance()` | Performs ultrasonic distance measurement routine |

### 8.2 Obstacle Decision Logic

1. Bot moves forward continuously.
2. Front distance is measured.
3. If distance is below threshold (20 cm):
   - Bot stops.
   - Left and right scan is performed.
   - Distances are printed for diagnostics.
   - Sensor returns to center.
   - Bot resumes forward movement.

---

## 9. Working Principle

### 9.1 Distance Measurement

- Sensor trigger pulse is generated for 10 microseconds.
- Echo pulse duration is measured using `pulseIn()`.
- Distance is computed using:

`distance_cm = (duration * 0.0343) / 2`

### 9.2 Navigation Cycle

1. Move forward.
2. Detect obstacle ahead.
3. Stop if obstacle is close.
4. Rotate servo to left and measure distance.
5. Rotate servo to right and measure distance.
6. Return servo to center and continue moving.

### 9.3 Debug Monitoring

Serial output includes:

- Current front distance.
- Left-side measured distance.
- Right-side measured distance.

This helps tune threshold and servo delays for better field performance.

---

## 10. Results / Output

### 10.1 Functional Validation

| Test Case | Expected Behavior | Outcome |
|---|---|---|
| Clear path | Robot continues forward | Successful |
| Obstacle within ~20 cm | Robot stops and scans | Successful |
| Left/right scan | Distances printed on serial monitor | Successful |
| Post-scan motion | Robot resumes forward movement | Successful |

### 10.2 Observed Performance

- Reliable short-range obstacle detection.
- Stable servo-based directional scanning.
- Simple autonomous behavior suitable for demos and foundational robotics training.

---

## 11. Technical Review - Correctness Assessment

| # | Observation | Status |
|---|---|---|
| 1 | Ultrasonic trigger/echo sequence is correctly implemented | Correct |
| 2 | Motor control abstraction into helper functions is clean and readable | Correct |
| 3 | Servo-based left/right scanning is operational and easy to calibrate | Correct |
| 4 | Threshold check (`distance < 20`) enables straightforward avoidance trigger | Correct |
| 5 | Current firmware scans but does not choose turn direction based on greater free space | Improvement opportunity |
| 6 | Blocking delays (`delay`, `pulseIn`) are acceptable for basic bot but limit responsiveness | Minor limitation |

**Overall verdict:** The system is functionally correct for a basic autonomous obstacle-avoiding robot and provides a good foundation for smarter path-planning upgrades.

---

## 12. Applications

- Beginner autonomous robotics learning.
- Classroom demonstration of sensor-based navigation.
- Indoor obstacle detection experiments.
- Prototype logic for service and delivery robots.
- Foundation platform for advanced SLAM/path planning exploration.

---

## 13. Future Improvements

| # | Improvement | Description |
|---|---|---|
| 1 | Directional Decision Logic | Turn toward side with larger measured free distance |
| 2 | Reverse + Turn Maneuver | Add backoff motion before turning near tight obstacles |
| 3 | Non-blocking Timing | Replace long delays with millis-based scheduling |
| 4 | Speed Control | Add PWM motor speed control for smooth navigation |
| 5 | Sensor Fusion | Add IR/LiDAR/IMU for better obstacle handling |
| 6 | Battery Monitoring | Add low-voltage warning and safe shutdown |
| 7 | Wireless Telemetry | Add Bluetooth/Wi-Fi debug and remote mode switching |
| 8 | Dynamic Threshold | Adjust obstacle threshold based on speed |

---

## 14. Conclusion

The Obstacle Avoiding Bot project successfully demonstrates autonomous forward navigation with real-time obstacle detection and servo-based directional scanning. Using low-cost components and straightforward firmware logic, the robot detects nearby objects, pauses safely, evaluates surrounding distances, and continues operation.

The project is an effective hands-on platform for understanding embedded control, sensor interfacing, and foundational robotic autonomy. With future upgrades in directional decision-making and non-blocking control, the system can evolve into a more intelligent mobile robot.

---

*Documentation prepared for ARC-SJEC project records | St. Joseph Engineering College, Mangaluru*