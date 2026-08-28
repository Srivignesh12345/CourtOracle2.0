# CourtOracle2.0 Hybrid Architecture: Laptop + ESP32

## Function Allocation Table

| Component | Current Location | New Location | Rationale |
|-----------|-----------------|--------------|-----------|
| **YOLO Object Detection** | Python (laptop) | Python (laptop) | Heavy ML inference requires CPU/GPU |
| **OpenCV Video Processing** | Python (laptop) | Python (laptop) | Frame capture, preprocessing, recording |
| **Object Tracking** | Python (laptop) | Python (laptop) | Centroid tracking, history management |
| **Goal Detection** | Python (laptop) | Python (laptop) | State machine logic based on tracked objects |
| **Foul Detection** | Python (laptop) | Python (laptop) | Velocity analysis, proximity detection |
| **Event Management** | Python (laptop) | Python (laptop) | Logging, timestamp formatting |
| **Video Overlay/Visualization** | Python (laptop) | Python (laptop) | Drawing bounding boxes, event alerts |
| **Motor Control (L/R)** | N/A | ESP32 C/C++ | PWM control for robot movement |
| **MPU6050 IMU** | N/A | ESP32 C/C++ | I2C sensor for orientation/acceleration |
| **HC-SR04 Ultrasonic** | N/A | ESP32 C/C++ | Distance sensing for obstacle avoidance |
| **Safety Monitoring** | N/A | ESP32 C/C++ | Emergency stop, watchdog, collision detection |
| **Laptop Communication** | N/A | Both | USB Serial or WiFi for command/control |
| **Robot Navigation Logic** | N/A | ESP32 C/C++ | PID control, path following based on laptop commands |

## System Architecture Overview

```
                 BASKETBALL CAMERA (USB/CSI)
                        │
                        ▼
                  ┌─────────────────┐
                  │     LAPTOP      │
                  │                 │
                  │  ┌───────────┐  │
                  │  │ YOLO Model │  │
                  │  └───────────┘  │
                  │  ┌───────────┐  │
                  │  │  OpenCV   │  │
                  │  └───────────┘  │
                  │  ┌───────────┐  │
                  │  │  Tracker  │  │
                  │  └───────────┘  │
                  │  ┌───────────┐  │
                  │  │ Goal/Foul │  │
                  │  └───────────┘  │
                  │  ┌───────────┐  │
                  │  │   Comm    │  │◄── Commands to ESP32
                  │  └───────────┘  │
                  │  ┌───────────┐  │
                  │  │ Recording │  │
                  │  └───────────┘  │
                  └────────┬────────┘
                           │
                    USB Serial / WiFi
                           │
                           ▼
                  ┌─────────────────┐
                  │     ESP32       │
                  │                 │
                  │  ┌───────────┐  │
                  │  │   Comm    │  │◄── Receives commands
                  │  └───────────┘  │
                  │  ┌───────────┐  │
                  │  │   Motor   │  │
                  │  │  Control  │  │
                  │  └───────────┘  │
                  │  ┌───────────┐  │
                  │  │  MPU6050  │  │
                  │  │   (I2C)   │  │
                  │  └───────────┘  │
                  │  ┌───────────┐  │
                  │  │  HC-SR04  │  │
                  │  │  (GPIO)   │  │
                  │  └───────────┘  │
                  │  ┌───────────┐  │
                  │  │  Safety   │  │
                  │  │ Monitor   │  │
                  │  └───────────┘  │
                  └────────┬────────┘
                           │
                    Motor Driver (L298N/TB6612)
                    ┌──────┴──────┐
                    ▼             ▼
                 Motor L      Motor R
```

## Communication Flow

### Laptop → ESP32 Commands
- `MOVE_FORWARD <speed>` - Move robot forward
- `MOVE_BACKWARD <speed>` - Move robot backward
- `TURN_LEFT <speed>` - Turn left
- `TURN_RIGHT <speed>` - Turn right
- `STOP` - Emergency stop
- `SET_SPEED <left> <right>` - Set individual motor speeds
- `GET_STATUS` - Request ESP32 status

### ESP32 → Laptop Telemetry
- `STATUS <left_speed> <right_speed> <battery> <uptime>`
- `OBSTACLE_DETECTED <distance> <direction>`
- `IMU_DATA <pitch> <roll> <yaw> <accel_x> <accel_y> <accel_z>`
- `EMERGENCY_STOP <reason>`

## Dataset Integration

The existing dataset structure:
- **Training**: 4394 labels (images missing - need download)
- **Validation**: 1255 labels (images missing - need download)
- **Test**: 628 labels (images missing - need download)
- **Classes**: 14 classes (basketball, goal, hoop, players, referee, rim)

### ML Training Workflow
1. Download images from Roboflow using provided URL
2. Verify dataset structure matches YOLO format
3. Train YOLOv8 model using Ultralytics
4. Export best.pt to `models/` directory
5. Validate model performance on test set

## Hardware Requirements

### ESP32 Components
- ESP32 Dev Board (ESP32-WROOM-32)
- L298N or TB6612FNG Motor Driver
- 2x DC Motors with wheels
- MPU6050 6-axis IMU sensor
- HC-SR04 Ultrasonic sensor
- Battery pack (Li-ion 2S or 3S)
- Voltage regulator (if needed)
- USB cable for programming/communication

### Pin Assignments (ESP32)
- Motor Driver IN1/IN2/IN3/IN4: GPIO 16,17,18,19
- Motor Driver ENA/ENB: GPIO 21,22 (PWM)
- MPU6050 SDA/SCL: GPIO 25,26 (I2C) - avoiding motor pin conflicts
- HC-SR04 Trigger/Echo: GPIO 4,5
- Serial TX/RX: GPIO 1,3 (USB)
