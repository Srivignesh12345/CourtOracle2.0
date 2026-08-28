# Testing Procedures and Troubleshooting Guide

## Testing Overview

This guide covers testing procedures for both the laptop-side Python application and the ESP32 firmware, including integration testing between the two systems.

## Phase 1: ESP32 Firmware Testing

### 1.1 Hardware Component Testing

#### Motor Control Test
**Purpose**: Verify motor driver and motors are working correctly.

**Test Script** (Python):
```python
from robot.robot_controller import RobotController
import time

robot = RobotController(port='COM3')
if robot.connect():
    robot.start_telemetry()
    
    # Test forward
    print("Testing forward...")
    robot.move_forward(150)
    time.sleep(2)
    robot.stop()
    
    # Test backward
    print("Testing backward...")
    robot.move_backward(150)
    time.sleep(2)
    robot.stop()
    
    # Test turn left
    print("Testing turn left...")
    robot.turn_left(150)
    time.sleep(2)
    robot.stop()
    
    # Test turn right
    print("Testing turn right...")
    robot.turn_right(150)
    time.sleep(2)
    robot.stop()
    
    # Test individual speeds
    print("Testing individual speeds...")
    robot.set_speed(100, 200)
    time.sleep(2)
    robot.stop()
    
    robot.disconnect()
else:
    print("Failed to connect")
```

**Expected Results**:
- Motors respond to commands
- Speed control works
- Direction changes work
- No unusual sounds or overheating

**Troubleshooting**:
- Motors not moving: Check power supply, wiring, and enable pins
- Motors only go one direction: Check IN1/IN2 and IN3/IN4 wiring
- Motors too weak: Increase PWM duty cycle or check battery voltage

#### IMU Sensor Test
**Purpose**: Verify MPU6050 is reading orientation and acceleration correctly.

**Test Script** (Python):
```python
from robot.robot_controller import RobotController
import time

robot = RobotController(port='COM3')
if robot.connect():
    robot.start_telemetry()
    
    for i in range(20):
        if robot.imu_data:
            print(f"Pitch: {robot.imu_data.pitch:.2f}, "
                  f"Roll: {robot.imu_data.roll:.2f}, "
                  f"Yaw: {robot.imu_data.yaw:.2f}")
            print(f"Accel: X={robot.imu_data.accel_x:.2f}, "
                  f"Y={robot.imu_data.accel_y:.2f}, "
                  f"Z={robot.imu_data.accel_z:.2f}")
        time.sleep(0.5)
    
    robot.disconnect()
```

**Expected Results**:
- Pitch and roll change when device is tilted
- Yaw changes when device is rotated
- Acceleration shows ~9.81 m/s² on Z axis when flat
- Values are stable when device is still

**Troubleshooting**:
- All zeros: Check I2C wiring (SDA/SCL)
- Erratic values: Check power supply, add decoupling capacitors
- No response: Verify MPU6050 address (0x68), check pull-up resistors

#### Ultrasonic Sensor Test
**Purpose**: Verify HC-SR04 distance measurement.

**Test Script** (Python):
```python
from robot.robot_controller import RobotController
import time

robot = RobotController(port='COM3')
if robot.connect():
    robot.start_telemetry()
    
    print("Place object at various distances...")
    for i in range(30):
        if robot.last_obstacle:
            print(f"Distance: {robot.last_obstacle.distance_cm} cm")
        time.sleep(0.5)
    
    robot.disconnect()
```

**Expected Results**:
- Distance readings are accurate (±3cm)
- Range: 2cm to 400cm
- Readings update at reasonable rate

**Troubleshooting**:
- Always 0: Check trigger/echo wiring, power supply
- Erratic readings: Check for interference, add timeout
- Max range issues: Check target reflectivity, angle

### 1.2 Safety System Testing

#### Emergency Stop Button Test
1. Press emergency stop button (GPIO 0)
2. Verify motors stop immediately
3. Check serial output for emergency message
4. Verify status LED turns on

#### Watchdog Timer Test
1. Disable safety task temporarily in code
2. Wait 5+ seconds
3. Verify ESP32 resets (watchdog timeout)

#### Obstacle Detection Test
1. Place object 20cm in front of ultrasonic sensor
2. Send forward command
3. Verify robot stops automatically
4. Check for obstacle alert in telemetry

#### Tip-Over Detection Test
1. Tilt robot beyond 45 degrees
2. Verify motors stop
3. Check for emergency alert

#### Low Battery Test
1. Simulate low battery (adjust threshold in code)
2. Verify warning at 10V
3. Verify emergency stop at 9V

### 1.3 Communication Testing

#### Command Latency Test
```python
from robot.robot_controller import RobotController
import time

robot = RobotController(port='COM3')
if robot.connect():
    robot.start_telemetry()
    
    latencies = []
    for i in range(100):
        start = time.time()
        robot.get_status()
        end = time.time()
        latencies.append((end - start) * 1000)  # ms
    
    avg_latency = sum(latencies) / len(latencies)
    print(f"Average latency: {avg_latency:.2f} ms")
    print(f"Max latency: {max(latencies):.2f} ms")
    
    robot.disconnect()
```

**Expected**: < 50ms average latency

#### Packet Loss Test
1. Send 1000 commands
2. Count acknowledgments
3. Verify < 1% packet loss

#### Checksum Verification Test
1. Send corrupted packets (modify checksum)
2. Verify ESP32 rejects them
3. Check for error messages

## Phase 2: Laptop-Side Testing

### 2.1 Detection System Testing

#### Mock Mode Test (No Model)
```bash
python main.py
```

**Expected Results**:
- System runs in simulation mode
- Mock detections are generated
- Tracking assigns consistent IDs
- Goal/foul detection triggers at expected frames
- Video output is generated

#### Real Model Test
1. Place trained model at `models/best.pt`
2. Run with test video
3. Verify detections appear
4. Check bounding boxes are accurate
5. Verify tracking consistency

### 2.2 Event Detection Testing

#### Goal Detection Test
1. Use video with clear goal event
2. Verify goal is detected at correct timestamp
3. Check confidence score
4. Verify cooldown prevents duplicate triggers

#### Foul Detection Test
1. Use video with player collision
2. Verify foul is detected
3. Check player IDs in event
4. Verify proximity and velocity thresholds

### 2.3 Integration Testing

#### End-to-End Test
1. Connect ESP32 via USB
2. Start laptop application
3. Verify robot connects
4. Play basketball video
5. Send robot commands based on video events
6. Verify robot responds
7. Check telemetry updates

#### Latency Test
1. Measure time from video event to robot response
2. Target: < 200ms total latency

## Phase 3: Integration Testing

### 3.1 Robot Navigation Test

**Scenario**: Robot follows basketball court events

1. Start video processing
2. When goal detected, robot moves forward
3. When foul detected, robot stops
4. When obstacle detected, robot avoids

**Test Code**:
```python
from robot.robot_controller import RobotController
from detection.detector import ObjectDetector
from tracking.tracker import ObjectTracker
from events.goal_detector import GoalDetector
from events.foul_detector import FoulDetector
import cv2

robot = RobotController(port='COM3')
robot.connect()
robot.start_telemetry()

detector = ObjectDetector()
tracker = ObjectTracker()
goal_detector = GoalDetector()
foul_detector = FoulDetector()

cap = cv2.VideoCapture('videos/test.mp4')

while cap.isOpened():
    ret, frame = cap.read()
    if not ret:
        break
    
    detections = detector.detect(frame, frame_id, fps)
    tracked = tracker.update(detections)
    
    goal_event = goal_detector.update(tracked, timestamp)
    foul_event = foul_detector.update(tracked, timestamp)
    
    if goal_event:
        robot.move_forward(100)
        print("Goal detected - moving forward")
    
    if foul_event:
        robot.stop()
        print("Foul detected - stopping")
    
    if robot.last_obstacle and robot.last_obstacle.distance_cm < 30:
        robot.stop()
        print("Obstacle detected - stopping")

robot.disconnect()
cap.release()
```

### 3.2 Stress Testing

#### Continuous Operation Test
1. Run system for 1 hour continuously
2. Monitor memory usage
3. Check for memory leaks
4. Verify no crashes

#### Command Flood Test
1. Send 1000 commands rapidly
2. Verify ESP32 handles load
3. Check for dropped commands

#### Sensor Noise Test
1. Operate in noisy environment
2. Verify IMU filtering works
3. Check ultrasonic reliability

## Troubleshooting Guide

### ESP32 Issues

#### ESP32 Won't Boot
**Symptoms**: No serial output, ESP32 doesn't respond

**Solutions**:
1. Check power supply (5V, >500mA)
2. Verify USB cable is data cable
3. Try different USB port
4. Press BOOT button while powering on
5. Check EN pin is pulled high
6. Reflash firmware

#### ESP32 Boots But No Communication
**Symptoms**: Boot messages appear, but no response to commands

**Solutions**:
1. Check UART pins (TX/RX)
2. Verify baud rate matches (115200)
3. Check USB driver installation
4. Try different COM port
5. Verify ground connection

#### Motors Not Responding
**Symptoms**: Commands sent but motors don't move

**Solutions**:
1. Check motor driver power (12V)
2. Verify enable pins (ENA/ENB)
3. Check direction pins (IN1-IN4)
4. Test motors directly with 12V
5. Check PWM signal with oscilloscope
6. Verify common ground

#### IMU Not Responding
**Symptoms**: No IMU data in telemetry

**Solutions**:
1. Check I2C wiring (SDA/SCL)
2. Verify pull-up resistors (4.7kΩ)
3. Check MPU6050 power (3.3V)
4. Scan I2C bus for device
5. Try different I2C address (0x68 or 0x69)
6. Replace MPU6050 if damaged

#### Ultrasonic Always Returns 0
**Symptoms**: Distance always 0cm

**Solutions**:
1. Check trigger/echo wiring
2. Verify 5V power supply
3. Add 10kΩ pull-up on echo pin
4. Check timeout value in code
5. Test with known distance
6. Replace HC-SR04 if damaged

### Laptop Issues

#### Model Loading Failed
**Symptoms**: Error loading YOLO model

**Solutions**:
1. Verify `models/best.pt` exists
2. Check file is not corrupted
3. Ensure Ultralytics is installed
4. Try with yolov8n.pt first
5. Check Python version compatibility

#### Video Processing Slow
**Symptoms**: Low FPS, lagging

**Solutions**:
1. Reduce image resolution
2. Use smaller YOLO model (yolov8n)
3. Enable GPU acceleration
4. Close other applications
5. Use faster CPU if available

#### Serial Connection Failed
**Symptoms**: Cannot connect to ESP32

**Solutions**:
1. Check COM port number
2. Verify ESP32 is powered on
3. Install USB drivers (CP210x/CH340)
4. Try different baud rate
5. Check pyserial installation
6. Test with other serial terminal

#### Robot Commands Not Executed
**Symptoms**: Commands sent but no response

**Solutions**:
1. Verify ESP32 is running firmware
2. Check serial monitor for errors
3. Verify checksum calculation
4. Test with simple commands first
5. Check emergency stop status

### Integration Issues

#### High Latency
**Symptoms**: Delay between command and response

**Solutions**:
1. Reduce telemetry frequency
2. Optimize communication protocol
3. Use WiFi instead of USB
4. Reduce image processing resolution
5. Profile code for bottlenecks

#### Packet Loss
**Symptoms**: Commands not reaching ESP32

**Solutions**:
1. Increase serial buffer size
2. Add retransmission logic
3. Check for electrical noise
4. Use shielded cables
5. Reduce baud rate if needed

#### Robot Behavior Erratic
**Symptoms**: Unpredictable movements

**Solutions**:
1. Check motor calibration
2. Verify PID tuning
3. Check for sensor drift
4. Add deadband to motor control
5. Implement smoothing filters

## Performance Benchmarks

### Expected Performance Metrics

| Metric | Target | Acceptable |
|--------|--------|------------|
| Command Latency | < 50ms | < 100ms |
| IMU Update Rate | 100Hz | > 50Hz |
| Ultrasonic Accuracy | ±3cm | ±5cm |
| Video FPS | 30 | > 15 |
| Detection FPS | 25 | > 10 |
| Packet Loss | < 0.1% | < 1% |
| Battery Life | 2h | 1h |

### How to Measure

#### Command Latency
```python
import time
start = time.time()
robot.move_forward(100)
# Wait for status update
latency = (time.time() - start) * 1000
```

#### IMU Update Rate
Count IMU telemetry packets over 10 seconds.

#### Detection FPS
Use OpenCV FPS counter in main loop.

## Test Checklist

Before deployment, verify:

- [ ] ESP32 firmware builds without errors
- [ ] ESP32 flashes successfully
- [ ] Serial communication works
- [ ] All motors respond correctly
- [ ] IMU works and is calibrated
- [ ] Ultrasonic sensor works
- [ ] Emergency stop button works
- [ ] Watchdog timer works
- [ ] Obstacle detection works
- [ ] Low battery detection works
- [ ] Python application starts
- [ ] YOLO model loads (or mock mode works)
- [ ] Video processing works
- [ ] Tracking assigns consistent IDs
- [ ] Goal detection triggers correctly
- [ ] Foul detection triggers correctly
- [ ] Robot controller connects
- [ ] Commands execute on robot
- [ ] Telemetry updates correctly
- [ ] Integration works end-to-end
- [ ] System runs for 1 hour without crash
