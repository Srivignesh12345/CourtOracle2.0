import os
import cv2
import numpy as np
from typing import List, Dict, Any
from config.config import MODEL_PATH, CONFIDENCE_THRESHOLD, CLASS_MAP
from detection.classes import get_class_name

class ObjectDetector:
    def __init__(self):
        self.model = None
        self.use_mock = False
        
        if os.path.exists(MODEL_PATH):
            try:
                from ultralytics import YOLO
                print(f"Loading YOLO model from {MODEL_PATH}...")
                self.model = YOLO(MODEL_PATH)
            except Exception as e:
                print(f"Failed to load model from {MODEL_PATH}: {e}. Falling back to simulation mode.")
                self.use_mock = True
        else:
            print(f"Model path {MODEL_PATH} not found. Running in simulation mode.")
            self.use_mock = True
            
    def detect(self, frame: np.ndarray, frame_id: int, fps: float) -> List[Dict[str, Any]]:
        """
        Runs object detection on the frame.
        Returns a list of detections:
        [
            {
                "class": "player",
                "confidence": 0.94,
                "bbox": [x1, y1, x2, y2],
                "timestamp": seconds
            },
            ...
        ]
        """
        timestamp = frame_id / fps
        
        if self.use_mock:
            return self._generate_mock_detections(frame, timestamp, frame_id)
            
        try:
            results = self.model(frame, verbose=False)[0]
            detections = []
            for box in results.boxes:
                conf = float(box.conf[0])
                if conf < CONFIDENCE_THRESHOLD:
                    continue
                cls_id = int(box.cls[0])
                class_name = get_class_name(cls_id)
                
                # Bounding box
                x1, y1, x2, y2 = map(int, box.xyxy[0].tolist())
                
                detections.append({
                    "class": class_name,
                    "confidence": conf,
                    "bbox": [x1, y1, x2, y2],
                    "timestamp": timestamp
                })
            return detections
        except Exception as e:
            print(f"Error during detection frame {frame_id}: {e}")
            return []

    def _generate_mock_detections(self, frame: np.ndarray, timestamp: float, frame_id: int) -> List[Dict[str, Any]]:
        """
        Generates realistic basketball game simulation coordinates for testing the tracking and event system.
        """
        h, w = frame.shape[:2]
        detections = []
        cycle_frame = frame_id % 200
        
        # Hoop is stationary
        hoop_x1, hoop_y1 = int(w * 0.8), int(h * 0.3)
        hoop_x2, hoop_y2 = hoop_x1 + 60, hoop_y1 + 40
        detections.append({
            "class": "hoop",
            "confidence": 0.95,
            "bbox": [hoop_x1, hoop_y1, hoop_x2, hoop_y2],
            "timestamp": timestamp
        })
        
        # Referee is relatively stationary on the sideline
        ref_x = int(w * 0.1) + int(5 * np.sin(frame_id * 0.02))
        ref_y = int(h * 0.7)
        detections.append({
            "class": "referee",
            "confidence": 0.88,
            "bbox": [ref_x, ref_y, ref_x + 40, ref_y + 90],
            "timestamp": timestamp
        })
        
        # Player 2 (defense) defending near the hoop
        p2_x = int(w * 0.70) + int(5 * np.cos(cycle_frame * 0.05))
        p2_y = int(h * 0.48) + int(5 * np.sin(cycle_frame * 0.05))

        # Player 1 (offense) moving smoothly towards player 2
        if cycle_frame < 55:
            # Smooth approach from w*0.3 to contact position
            start_x = int(w * 0.3)
            end_x = p2_x - 35
            t_approach = cycle_frame / 55.0
            p1_x = int(start_x + t_approach * (end_x - start_x))
            p1_y = int(h * 0.5) + int(10 * np.sin(cycle_frame * 0.05))
        elif 55 <= cycle_frame <= 70:
            # Contact/Collision phase (moving together)
            p1_x = p2_x - 35
            p1_y = p2_y + 10
        else:
            # Post-collision: Player 1 rebounds/slows down
            p1_x = p2_x - 35 - int(1.5 * (cycle_frame - 70))
            p1_y = p2_y + 10 + int(5 * np.sin((cycle_frame - 70) * 0.1))
            
        detections.append({
            "class": "player",
            "confidence": 0.92,
            "bbox": [p1_x, p1_y, p1_x + 50, p1_y + 110],
            "timestamp": timestamp
        })
        
        detections.append({
            "class": "player",
            "confidence": 0.90,
            "bbox": [p2_x, p2_y, p2_x + 50, p2_y + 110],
            "timestamp": timestamp
        })
        
        # Ball trajectory (shot simulation triggering at specific frame ranges)
        # We will simulate a shot starting at frame 100, reaching peak at frame 120, entering hoop at 135
        cycle_frame = frame_id % 200
        
        if 100 <= cycle_frame <= 150:
            t = (cycle_frame - 100) / 35.0  # Normalized time for shot
            # Starting at Player 1's position at cycle_frame=100
            start_x, start_y = int(w * 0.3) + 250, int(h * 0.5) + 30
            # Target is hoop center
            target_x = (hoop_x1 + hoop_x2) // 2
            target_y = (hoop_y1 + hoop_y2) // 2
            
            # Parabolic trajectory
            ball_x = int(start_x + t * (target_x - start_x))
            # Y coordinate peaks in the middle
            ball_y = int(start_y + t * (target_y - start_y) - 150 * np.sin(np.pi * t))
            
            detections.append({
                "class": "basketball",
                "confidence": 0.85,
                "bbox": [ball_x - 10, ball_y - 10, ball_x + 10, ball_y + 10],
                "timestamp": timestamp
            })
        else:
            # Ball is dribbled by Player 1
            ball_x = p1_x + 55
            ball_y = p1_y + 80 + int(15 * np.abs(np.sin(frame_id * 0.2)))
            detections.append({
                "class": "basketball",
                "confidence": 0.85,
                "bbox": [ball_x - 10, ball_y - 10, ball_x + 10, ball_y + 10],
                "timestamp": timestamp
            })
            
        return detections
