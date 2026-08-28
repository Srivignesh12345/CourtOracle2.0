"""
Robot Controller Module
Handles communication with ESP32 for motor control and sensor telemetry
"""

import serial
import struct
import threading
import time
from typing import Optional, Tuple, Dict, Any
from dataclasses import dataclass

# Protocol Constants
HEADER_BYTE = 0xAA
FOOTER_BYTE = 0x55
MAX_PAYLOAD_LEN = 32

# Command Codes
CMD_MOVE_FORWARD = 0x01
CMD_MOVE_BACKWARD = 0x02
CMD_TURN_LEFT = 0x03
CMD_TURN_RIGHT = 0x04
CMD_STOP = 0x05
CMD_SET_SPEED = 0x06
CMD_GET_STATUS = 0x07
CMD_EMERGENCY_STOP = 0x08

# Telemetry Codes
TEL_STATUS = 0x10
TEL_OBSTACLE = 0x11
TEL_IMU_DATA = 0x12
TEL_EMERGENCY = 0x13
TEL_ACK = 0x14


@dataclass
class RobotStatus:
    """Current robot status from ESP32"""
    left_speed: int
    right_speed: int
    battery_mv: int
    uptime_ms: int


@dataclass
class IMUData:
    """IMU sensor data"""
    pitch: float  # degrees
    roll: float   # degrees
    yaw: float    # degrees
    accel_x: float  # m/s^2
    accel_y: float  # m/s^2
    accel_z: float  # m/s^2


@dataclass
class ObstacleAlert:
    """Obstacle detection alert"""
    distance_cm: int
    direction: int


class RobotController:
    """Controller for ESP32-based robot communication"""
    
    def __init__(self, port: str = 'COM3', baudrate: int = 115200):
        self.port = port
        self.baudrate = baudrate
        self.serial_conn: Optional[serial.Serial] = None
        self.connected = False
        self.lock = threading.Lock()
        
        # Telemetry storage
        self.status: Optional[RobotStatus] = None
        self.imu_data: Optional[IMUData] = None
        self.last_obstacle: Optional[ObstacleAlert] = None
        self.emergency_active = False
        self.emergency_reason = ""
        
        # Telemetry thread
        self.telemetry_thread: Optional[threading.Thread] = None
        self.running = False
        
    def connect(self) -> bool:
        """Connect to ESP32 via serial"""
        try:
            self.serial_conn = serial.Serial(
                port=self.port,
                baudrate=self.baudrate,
                timeout=0.1
            )
            self.connected = True
            print(f"Connected to ESP32 on {self.port}")
            return True
        except serial.SerialException as e:
            print(f"Failed to connect to ESP32: {e}")
            return False
    
    def disconnect(self):
        """Disconnect from ESP32"""
        self.running = False
        if self.telemetry_thread:
            self.telemetry_thread.join(timeout=1.0)
        if self.serial_conn:
            self.serial_conn.close()
        self.connected = False
        print("Disconnected from ESP32")
    
    def start_telemetry(self):
        """Start telemetry receiving thread"""
        if not self.connected:
            return False
        
        self.running = True
        self.telemetry_thread = threading.Thread(target=self._telemetry_loop, daemon=True)
        self.telemetry_thread.start()
        return True
    
    def _calculate_checksum(self, data: bytes) -> int:
        """Calculate XOR checksum"""
        checksum = 0
        for byte in data:
            checksum ^= byte
        return checksum
    
    def _build_command(self, cmd: int, payload: bytes = b'') -> bytes:
        """Build command packet"""
        length = len(payload)
        packet = bytes([HEADER_BYTE, cmd, length]) + payload
        checksum = self._calculate_checksum(packet)
        packet += bytes([checksum, FOOTER_BYTE])
        return packet
    
    def _send_command(self, cmd: int, payload: bytes = b'') -> bool:
        """Send command to ESP32"""
        if not self.connected:
            print("Not connected to ESP32")
            return False
        
        with self.lock:
            try:
                packet = self._build_command(cmd, payload)
                self.serial_conn.write(packet)
                self.serial_conn.flush()
                return True
            except serial.SerialException as e:
                print(f"Error sending command: {e}")
                return False
    
    def _parse_telemetry(self, data: bytes) -> Optional[Dict]:
        """Parse telemetry packet from ESP32"""
        if len(data) < 6:
            return None
        
        if data[0] != HEADER_BYTE or data[-1] != FOOTER_BYTE:
            return None
        
        tel_type = data[1]
        length = data[2]
        
        if len(data) < length + 5:
            return None
        
        payload = data[3:3+length]
        checksum = data[3+length]
        
        # Verify checksum
        calc_checksum = self._calculate_checksum(data[:3+length])
        if calc_checksum != checksum:
            print(f"Checksum mismatch: expected {calc_checksum}, got {checksum}")
            return None
        
        return {'type': tel_type, 'payload': payload}
    
    def _telemetry_loop(self):
        """Background thread for receiving telemetry"""
        buffer = bytearray()
        
        while self.running:
            try:
                if self.serial_conn.in_waiting > 0:
                    data = self.serial_conn.read(self.serial_conn.in_waiting)
                    buffer.extend(data)
                    
                    # Try to parse packets
                    while len(buffer) >= 6:
                        # Find header
                        header_idx = buffer.find(HEADER_BYTE)
                        if header_idx == -1:
                            buffer.clear()
                            break
                        
                        # Remove data before header
                        if header_idx > 0:
                            buffer = buffer[header_idx:]
                        
                        # Check if we have a complete packet
                        length = buffer[2]
                        packet_len = length + 5
                        if len(buffer) < packet_len:
                            break
                        
                        # Parse packet
                        packet = bytes(buffer[:packet_len])
                        result = self._parse_telemetry(packet)
                        
                        if result:
                            self._handle_telemetry(result)
                            buffer = buffer[packet_len:]
                        else:
                            buffer = buffer[1:]  # Skip invalid byte
                
                time.sleep(0.01)
                
            except serial.SerialException as e:
                print(f"Telemetry error: {e}")
                break
        
    def _handle_telemetry(self, result: Dict):
        """Handle received telemetry"""
        tel_type = result['type']
        payload = result['payload']
        
        if tel_type == TEL_STATUS:
            # Parse status: left_speed(2), right_speed(2), battery_mv(2), uptime_ms(4)
            left_speed, right_speed, battery_mv, uptime_ms = struct.unpack('<hhHI', payload)
            self.status = RobotStatus(left_speed, right_speed, battery_mv, uptime_ms)
            
        elif tel_type == TEL_IMU_DATA:
            # Parse IMU: pitch(2), roll(2), yaw(2), accel_x(2), accel_y(2), accel_z(2)
            pitch, roll, yaw, ax, ay, az = struct.unpack('<hhhhhh', payload)
            self.imu_data = IMUData(
                pitch=pitch/100.0, roll=roll/100.0, yaw=yaw/100.0,
                accel_x=ax/100.0, accel_y=ay/100.0, accel_z=az/100.0
            )
            
        elif tel_type == TEL_OBSTACLE:
            # Parse obstacle: distance_cm(2), direction(1)
            distance, direction = struct.unpack('<HB', payload)
            self.last_obstacle = ObstacleAlert(distance, direction)
            print(f"Obstacle detected: {distance}cm, direction={direction}")
            
        elif tel_type == TEL_EMERGENCY:
            # Parse emergency: reason_code(1), reason_str(16)
            reason_code = payload[0]
            reason_str = payload[1:17].decode('ascii').rstrip('\x00')
            self.emergency_active = True
            self.emergency_reason = reason_str
            print(f"EMERGENCY: {reason_str} (code={reason_code})")
    
    # Public command methods
    def move_forward(self, speed: int):
        """Move robot forward (speed: 0-255)"""
        payload = struct.pack('<h', speed)
        return self._send_command(CMD_MOVE_FORWARD, payload)
    
    def move_backward(self, speed: int):
        """Move robot backward (speed: 0-255)"""
        payload = struct.pack('<h', speed)
        return self._send_command(CMD_MOVE_BACKWARD, payload)
    
    def turn_left(self, speed: int):
        """Turn robot left (speed: 0-255)"""
        payload = struct.pack('<h', speed)
        return self._send_command(CMD_TURN_LEFT, payload)
    
    def turn_right(self, speed: int):
        """Turn robot right (speed: 0-255)"""
        payload = struct.pack('<h', speed)
        return self._send_command(CMD_TURN_RIGHT, payload)
    
    def stop(self):
        """Stop robot"""
        return self._send_command(CMD_STOP)
    
    def set_speed(self, left: int, right: int):
        """Set individual motor speeds (-255 to 255)"""
        payload = struct.pack('<hh', left, right)
        return self._send_command(CMD_SET_SPEED, payload)
    
    def get_status(self) -> Optional[RobotStatus]:
        """Request and return robot status"""
        self._send_command(CMD_GET_STATUS)
        time.sleep(0.1)  # Wait for response
        return self.status
    
    def emergency_stop(self):
        """Trigger emergency stop"""
        return self._send_command(CMD_EMERGENCY_STOP)
    
    def clear_emergency(self):
        """Clear emergency state (requires ESP32 support)"""
        self.emergency_active = False
        self.emergency_reason = ""
