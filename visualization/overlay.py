import cv2
import numpy as np
from typing import List, Dict, Any, Optional

class VideoOverlay:
    def __init__(self):
        # Color mapping (BGR)
        self.colors = {
            "player": (255, 128, 0),     # Blueish-cyan
            "referee": (0, 255, 255),    # Yellow
            "basketball": (0, 102, 255), # Orange
            "hoop": (0, 0, 255)          # Red
        }

    def draw(self, frame: np.ndarray, tracked_objects: List[Dict[str, Any]], 
             active_event: Optional[Dict[str, Any]], timestamp: float) -> np.ndarray:
        """
        Draws overlays on the video frame.
        """
        annotated_frame = frame.copy()
        
        # Header / Title Card
        cv2.rectangle(annotated_frame, (10, 10), (320, 50), (0, 0, 0), -1)
        cv2.putText(annotated_frame, "COURTORACLE v1.0", (20, 38), 
                    cv2.FONT_HERSHEY_SIMPLEX, 0.7, (255, 255, 255), 2)

        # Draw tracked objects
        for obj in tracked_objects:
            cls = obj["class"]
            tid = obj["track_id"]
            bbox = obj["bbox"]
            color = self.colors.get(cls, (0, 255, 0))
            
            # Draw bbox
            x1, y1, x2, y2 = bbox
            cv2.rectangle(annotated_frame, (x1, y1), (x2, y2), color, 2)
            
            # Label
            if cls == "basketball":
                label = "Ball"
            elif cls == "hoop":
                label = "Hoop"
            else:
                label = f"{cls.capitalize()} {tid}"
                
            cv2.putText(annotated_frame, label, (x1, y1 - 10), 
                        cv2.FONT_HERSHEY_SIMPLEX, 0.5, color, 2)
            
        # Draw active event alert
        if active_event:
            ev_type = active_event.get("event", "")
            ts = active_event.get("timestamp", 0.0)
            
            # Display flashing red/green event bar at the top center
            bar_color = (0, 0, 255) if "FOUL" in ev_type else (0, 255, 0)
            text_color = (255, 255, 255)
            
            h, w = frame.shape[:2]
            cv2.rectangle(annotated_frame, (w // 2 - 200, 15), (w // 2 + 200, 55), bar_color, -1)
            
            event_desc = f"{ev_type}: {ts:.2f}s"
            cv2.putText(annotated_frame, event_desc, (w // 2 - 150, 42), 
                        cv2.FONT_HERSHEY_SIMPLEX, 0.8, text_color, 2)

        # Draw running timestamp at bottom-left
        minutes = int(timestamp) // 60
        secs = int(timestamp) % 60
        centiseconds = int((timestamp - int(timestamp)) * 100)
        time_str = f"TIME: {minutes:02d}:{secs:02d}.{centiseconds:02d}"
        
        h, w = frame.shape[:2]
        cv2.rectangle(annotated_frame, (10, h - 50), (220, h - 10), (0, 0, 0), -1)
        cv2.putText(annotated_frame, time_str, (20, h - 25), 
                    cv2.FONT_HERSHEY_SIMPLEX, 0.6, (255, 255, 255), 2)
                    
        return annotated_frame
