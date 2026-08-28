# ESP32 Firmware Build and Flash Instructions

## Prerequisites

### Hardware Requirements
- ESP32 development board (ESP32-WROOM-32 recommended)
- USB data cable (micro-USB or USB-C depending on board)
- L298N or TB6612FNG motor driver
- 2x DC motors with wheels
- MPU6050 IMU sensor
- HC-SR04 ultrasonic sensor
- Battery pack (Li-ion 2S or 3S, 7.4V-11.1V)
- Breadboard and jumper wires

### Software Requirements (Windows)

1. **ESP-IDF Framework**
   - Download ESP-IDF from: https://dl.espressif.com/dl/esp-idf/
   - Or use online installer: https://dl.espressif.com/dl/esp-idf-tools-setup-2.11.exe
   - Follow the installation wizard
   - After installation, run the ESP-IDF environment setup:
     ```cmd
     %USERPROFILE%\.espressif\esp-idf\install.bat
     %USERPROFILE%\.espressif\esp-idf\export.bat
     ```

2. **Build Tools**
   - CMake (included with ESP-IDF)
   - Ninja build system (included with ESP-IDF)
   - Python 3.8+ (included with ESP-IDF)
   - Git (included with ESP-IDF)

3. **Alternative: PlatformIO (Simpler)**
   ```cmd
   pip install platformio
   ```
   This is easier for beginners but uses a different build system.

## ESP-IDF Build Method (Recommended)

### Step 1: Setup Environment

Open Command Prompt or PowerShell and run:
```cmd
cd C:\Users\%USERNAME%\.espressif\esp-idf
export.bat
```

### Step 2: Navigate to Project

```cmd
cd C:\Users\Admin\Desktop\CourtOracle2.0-main\esp32_firmware
```

### Step 3: Configure Project

```cmd
idf.py set-target esp32
idf.py menuconfig
```

In menuconfig, you can adjust:
- UART baud rate (default: 115200)
- PWM frequency (default: 1000Hz)
- Watchdog timeout (default: 5s)

Press 'S' to save and 'Q' to quit.

### Step 4: Build Firmware

```cmd
idf.py build
```

This will compile all source files and generate the firmware binary.

### Step 5: Flash to ESP32

Connect ESP32 via USB. Check COM port in Device Manager (e.g., COM3).

```cmd
idf.py -p COM3 flash
```

### Step 6: Monitor Serial Output

```cmd
idf.py -p COM3 monitor
```

To flash and monitor in one command:
```cmd
idf.py -p COM3 flash monitor
```

Press `Ctrl+]` to exit monitor.

## PlatformIO Build Method (Alternative)

### Step 1: Install PlatformIO

```cmd
pip install platformio
```

### Step 2: Create PlatformIO Configuration

Create `esp32_firmware/platformio.ini`:

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = espidf
monitor_speed = 115200
lib_deps = 
    ; Add any additional libraries here
```

### Step 3: Build

```cmd
cd esp32_firmware
pio run
```

### Step 4: Flash

```cmd
pio run --target upload
```

### Step 5: Monitor

```cmd
pio device monitor
```

## Troubleshooting Build Issues

### "python not found" Error
- Ensure Python is installed and in PATH
- ESP-IDF includes Python in its installation

### "cmake not found" Error
- Re-run ESP-IDF installation
- Ensure CMake is in PATH

### "port not found" Error
- Check Device Manager for correct COM port
- Install USB drivers (CP210x or CH340 depending on board)
- Try different USB cable (data cable, not charge-only)

### "flash write failed" Error
- Press BOOT button on ESP32 when flashing
- Ensure ESP32 is in download mode
- Try lower baud rate: `idf.py -p COM3 -b 460800 flash`

### "connection timeout" Error
- Disconnect and reconnect USB
- Press EN/RESET button before flashing
- Check USB cable quality

## Hardware Wiring Guide

### ESP32 to L298N Motor Driver

| ESP32 Pin | L298N Pin | Function |
|-----------|-----------|----------|
| GPIO 16   | IN1       | Left motor direction 1 |
| GPIO 17   | IN2       | Left motor direction 2 |
| GPIO 18   | IN3       | Right motor direction 1 |
| GPIO 19   | IN4       | Right motor direction 2 |
| GPIO 21   | ENA       | Left motor speed (PWM) |
| GPIO 22   | ENB       | Right motor speed (PWM) |
| GND       | GND       | Common ground |
| VIN       | 12V       | Motor power (from battery) |

### ESP32 to MPU6050 (I2C)

| ESP32 Pin | MPU6050 Pin | Function |
|-----------|-------------|----------|
| GPIO 25   | SDA         | I2C data |
| GPIO 26   | SCL         | I2C clock |
| 3.3V      | VCC         | Power |
| GND       | GND         | Ground |

**Note**: GPIO 25/26 are used to avoid conflict with motor pins.

### ESP32 to HC-SR04

| ESP32 Pin | HC-SR04 Pin | Function |
|-----------|-------------|----------|
| GPIO 4    | Trigger     | Ultrasonic trigger |
| GPIO 5    | Echo        | Ultrasonic echo |
| 5V        | VCC         | Power |
| GND       | GND         | Ground |

### Power Connections

- **Battery** → L298N VIN (motor power)
- **Battery** → ESP32 VIN or 5V pin (via voltage regulator if >5V)
- **Common Ground**: Connect all GND pins together

## First Boot Verification

After flashing, you should see serial output similar to:

```
I (123) MAIN: CourtOracle Robot Firmware Starting...
I (145) MOTOR_CTRL: Initializing motor control
I (167) MOTOR_CTRL: Motor control initialized
I (189) IMU_SENSOR: Initializing MPU6050 IMU
I (234) IMU_SENSOR: MPU6050 initialized successfully
I (256) IMU_SENSOR: Calibrating IMU - keep device still
I (1256) IMU_SENSOR: Calibration complete
I (1278) ULTRASONIC: Initializing HC-SR04 ultrasonic sensor
I (1290) ULTRASONIC: Ultrasonic sensor initialized
I (1312) SAFETY: Initializing safety systems
I (1324) SAFETY: Safety systems initialized
I (1346) COMMUNICATION: Initializing UART communication
I (1358) COMMUNICATION: UART communication initialized
I (1380) MAIN: All hardware initialized
```

## Erasing Flash (Clean Slate)

If you need to completely erase the ESP32 flash:

```cmd
idf.py -p COM3 erase-flash
```

Then re-flash the firmware.

## OTA Updates (Advanced)

For over-the-air updates, you would need to:
1. Enable OTA partition scheme in menuconfig
2. Implement OTA update handler in firmware
3. Serve firmware binary via HTTP server

This is beyond the scope of basic setup but is documented in ESP-IDF OTA examples.

## Production Build

For production, consider:
- Enable flash encryption in menuconfig
- Set appropriate CPU frequency (240MHz for performance, 80MHz for power saving)
- Disable debug output to reduce size
- Optimize for size: `-Os` compiler flag
