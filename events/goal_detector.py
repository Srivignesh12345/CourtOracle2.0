from typing import List, Dict, Any, Optional
import numpy as np
from config.config import GOAL_HOOP_BUFFER

class GoalDetector:
    def __init__(self):
        # States: 
        # "FAR" - Ball is far from the hoop
        # "APPROACHING" - Ball is close to and moving towards the hoop
        # "ENTERING" - Ball is above the rim within hoop width
        # "CROSSING" - Ball has crossed the rim downwards
        self.state = "FAR"
        self.frames_in_state = 0
        self.last_ball_pos = None
        self.cooldown_frames = 0  # Avoid multiple triggers for the same goal

    def update(self, tracked_objects: List[Dict[str, Any]], timestamp: float) -> Optional[Dict[str, Any]]:
        """
        Updates the goal detection state machine.
        Returns a goal event if detected:
        {
            "event": "GOAL",
            "timestamp": float,
            "confidence": float
        }
        """
        if self.cooldown_frames > 0:
            self.cooldown_frames -= 1
            return None

        # Find ball and hoop
        ball = next((obj for obj in tracked_objects if obj["class"] == "basketball"), None)
        hoop = next((obj for obj in tracked_objects if obj["class"] == "hoop"), None)

        if not ball or not hoop:
            return None

        bx, by = ball["center"]
        hx1, hy1, hx2, hy2 = hoop["bbox"]
        
        hoop_center_x = (hx1 + hx2) // 2
        hoop_w = hx2 - hx1
        hoop_h = hy2 - hy1
        
        # Distance from ball to hoop center
        dist_to_hoop = np.hypot(bx - hoop_center_x, by - hy1)
        
        event = None

        # State transition logic
        if self.state == "FAR":
            # If ball gets inside the buffer zone and is above the hoop rim
            if dist_to_hoop < (hoop_w + GOAL_HOOP_BUFFER) and by < hy2:
                self.state = "APPROACHING"
                self.frames_in_state = 0
                
        elif self.state == "APPROACHING":
            # Ball should enter the region directly above the rim
            in_horizontal_range = hx1 - 10 <= bx <= hx2 + 10
            is_above_rim = by < hy1
            
            if in_horizontal_range and is_above_rim and dist_to_hoop < hoop_w * 1.5:
                self.state = "ENTERING"
                self.frames_in_state = 0
            elif dist_to_hoop > (hoop_w + GOAL_HOOP_BUFFER + 50):
                self.state = "FAR"
                
        elif self.state == "ENTERING":
            # Ball crosses the rim line (hy1) downwards
            in_horizontal_range = hx1 - 10 <= bx <= hx2 + 10
            crossed_below_rim = by >= hy1
            
            # Check if ball was previously above rim and now is crossing/has crossed below
            if in_horizontal_range and crossed_below_rim and by < hy2 + 20:
                self.state = "CROSSING"
                self.frames_in_state = 0
            elif dist_to_hoop > (hoop_w + GOAL_HOOP_BUFFER + 50) or by < hy1 - 100:
                # Reset if ball moves too far away or flies way back up
                self.state = "FAR"
                
        elif self.state == "CROSSING":
            # Ball continues moving down past the hoop
            if by > hy1:
                event = {
                    "event": "GOAL",
                    "timestamp": timestamp,
                    "confidence": float(ball.get("confidence", 0.85))
                }
                self.state = "FAR"
                self.cooldown_frames = 30  # Cooldown of 30 frames (~1 sec)
            else:
                self.state = "FAR"

        self.frames_in_state += 1
        self.last_ball_pos = (bx, by)
        
        return event
