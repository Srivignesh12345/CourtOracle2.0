from typing import List, Dict, Any, Optional, Tuple
import numpy as np
from config.config import FOUL_PROXIMITY_THRESHOLD, FOUL_VELOCITY_CHANGE_THRESHOLD

class FoulDetector:
    def __init__(self):
        self.cooldown_frames = 0
        # Store recent history of players for velocity and deflection analysis:
        # {player_id: [(center_x, center_y, vx, vy), ...]}
        self.player_histories = {}

    def update(self, tracked_objects: List[Dict[str, Any]], timestamp: float) -> Optional[Dict[str, Any]]:
        """
        Updates foul detection logic.
        Returns a potential foul event if detected:
        {
            "event": "POTENTIAL_FOUL",
            "timestamp": float,
            "confidence": float,
            "players": List[int]
        }
        """
        if self.cooldown_frames > 0:
            self.cooldown_frames -= 1
            return None

        # Filter objects
        players = [obj for obj in tracked_objects if obj["class"] == "player"]
        ball = next((obj for obj in tracked_objects if obj["class"] == "basketball"), None)

        # Update histories
        active_ids = set()
        for p in players:
            pid = p["track_id"]
            active_ids.add(pid)
            bx, by = p["center"]
            vx, vy = p["velocity"]
            
            if pid not in self.player_histories:
                self.player_histories[pid] = []
            self.player_histories[pid].append((bx, by, vx, vy))
            
            # Keep history short (last 10 frames)
            if len(self.player_histories[pid]) > 10:
                self.player_histories[pid].pop(0)

        # Clean up inactive players
        for pid in list(self.player_histories.keys()):
            if pid not in active_ids:
                del self.player_histories[pid]

        # Need at least two players to have a foul
        if len(players) < 2:
            return None

        # Check all player pairs
        for i in range(len(players)):
            for j in range(i + 1, len(players)):
                p1 = players[i]
                p2 = players[j]
                
                p1_id, p2_id = p1["track_id"], p2["track_id"]
                c1, c2 = p1["center"], p2["center"]
                
                dist = np.hypot(c1[0] - c2[0], c1[1] - c2[1])
                
                # Check proximity threshold
                if dist < FOUL_PROXIMITY_THRESHOLD:
                    # Check if ball is nearby (foul usually happens around play/ball possession)
                    ball_near = False
                    if ball:
                        b_c = ball["center"]
                        dist_to_ball = min(np.hypot(c1[0] - b_c[0], c1[1] - b_c[1]), 
                                           np.hypot(c2[0] - b_c[0], c2[1] - b_c[1]))
                        if dist_to_ball < 150:
                            ball_near = True
                    
                    # If ball is not near, less likely to be a foul event of interest
                    if not ball_near:
                        continue
                        
                    # Check relative velocity / sudden disturbance
                    v1 = p1["velocity"]
                    v2 = p2["velocity"]
                    
                    # Did they collide? High relative speed towards each other
                    rel_vx = v1[0] - v2[0]
                    rel_vy = v1[1] - v2[1]
                    rel_speed = np.hypot(rel_vx, rel_vy)
                    
                    # Check for sudden velocity disturbance (deceleration or deflection)
                    p1_disturbed = self._is_sudden_change(p1_id)
                    p2_disturbed = self._is_sudden_change(p2_id)
                    
                    if p1_disturbed or p2_disturbed:
                        self.cooldown_frames = 45  # Cooldown (~1.5s)
                        return {
                            "event": "POTENTIAL_FOUL",
                            "timestamp": timestamp,
                            "confidence": 0.75,
                            "players": [p1_id, p2_id]
                        }

        return None

    def _is_sudden_change(self, player_id: int) -> bool:
        history = self.player_histories.get(player_id, [])
        if len(history) < 4:
            return False
            
        # Get recent velocities
        vels = [np.hypot(h[2], h[3]) for h in history[-4:]]
        
        # Calculate velocity difference between consecutive frames
        for i in range(1, len(vels)):
            if abs(vels[i] - vels[i-1]) > FOUL_VELOCITY_CHANGE_THRESHOLD:
                return True
        return False
