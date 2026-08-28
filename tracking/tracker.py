from typing import List, Dict, Any
import numpy as np

class ObjectTracker:
    def __init__(self, max_disappeared: int = 15):
        self.next_id = 1
        # Structured as: {track_id: {"class": class_name, "bbox": bbox, "center": center, "disappeared": count, "history": [centers]}}
        self.tracks = {}
        self.max_disappeared = max_disappeared

    def _calculate_iou(self, boxA, boxB) -> float:
        xA = max(boxA[0], boxB[0])
        yA = max(boxA[1], boxB[1])
        xB = min(boxA[2], boxB[2])
        yB = min(boxA[3], boxB[3])
        interArea = max(0, xB - xA) * max(0, yB - yA)
        boxAArea = (boxA[2] - boxA[0]) * (boxA[3] - boxA[0])
        boxBArea = (boxB[2] - boxB[0]) * (boxB[3] - boxB[0])
        unionArea = float(boxAArea + boxBArea - interArea)
        if unionArea == 0:
            return 0.0
        return interArea / unionArea

    def update(self, detections: List[Dict[str, Any]]) -> List[Dict[str, Any]]:
        """
        Updates the tracker with new detections.
        Returns a list of tracked objects:
        [
            {
                "track_id": int,
                "class": str,
                "bbox": [x1, y1, x2, y2],
                "center": [x, y],
                "velocity": [vx, vy],
                "timestamp": float
            }
        ]
        """
        # Group detections by class to track classes independently
        detections_by_class = {}
        for det in detections:
            cls = det["class"]
            if cls not in detections_by_class:
                detections_by_class[cls] = []
            detections_by_class[cls].append(det)

        tracked_outputs = []

        # Update each class independently (players track against players, etc.)
        for cls in ["player", "referee", "basketball", "hoop"]:
            class_dets = detections_by_class.get(cls, [])
            
            # Find existing tracks for this class
            existing_ids = [tid for tid, track in self.tracks.items() if track["class"] == cls]
            
            if not existing_ids:
                # Register all detections as new tracks
                for det in class_dets:
                    self._register(det)
            elif not class_dets:
                # Increment disappeared count for all existing tracks of this class
                for tid in existing_ids:
                    self.tracks[tid]["disappeared"] += 1
            else:
                # Match existing tracks with detections using Centroid & Bbox Overlap
                track_centers = [self.tracks[tid]["center"] for tid in existing_ids]
                det_centers = []
                for det in class_dets:
                    bbox = det["bbox"]
                    det_centers.append([(bbox[0] + bbox[2]) // 2, (bbox[1] + bbox[3]) // 2])

                # Distance matrix
                D = np.linalg.norm(np.array(track_centers)[:, np.newaxis] - np.array(det_centers), axis=2)
                
                # Matching logic
                rows = D.min(axis=1).argsort()
                cols = D.argmin(axis=1)[rows]
                
                used_rows = set()
                used_cols = set()
                
                for r, c in zip(rows, cols):
                    if r in used_rows or c in used_cols:
                        continue
                        
                    # Threshold check: don't match if they are too far apart
                    if D[r, c] > 150: 
                        continue
                        
                    tid = existing_ids[r]
                    det = class_dets[c]
                    self._update_track(tid, det)
                    used_rows.add(r)
                    used_cols.add(c)
                
                # Unmatched tracks
                unmatched_rows = set(range(len(existing_ids))) - used_rows
                for r in unmatched_rows:
                    tid = existing_ids[r]
                    self.tracks[tid]["disappeared"] += 1
                    
                # Unmatched detections
                unmatched_cols = set(range(len(class_dets))) - used_cols
                for c in unmatched_cols:
                    self._register(class_dets[c])

        # Clean up old tracks and prepare outputs
        for tid in list(self.tracks.keys()):
            if self.tracks[tid]["disappeared"] > self.max_disappeared:
                del self.tracks[tid]
            else:
                track = self.tracks[tid]
                # Calculate velocity based on recent history
                vx, vy = 0.0, 0.0
                if len(track["history"]) >= 2:
                    c_prev = track["history"][-2]
                    c_curr = track["history"][-1]
                    vx = c_curr[0] - c_prev[0]
                    vy = c_curr[1] - c_prev[1]
                
                tracked_outputs.append({
                    "track_id": tid,
                    "class": track["class"],
                    "bbox": track["bbox"],
                    "center": track["center"],
                    "velocity": [vx, vy],
                    "timestamp": track.get("timestamp", 0.0)
                })

        return tracked_outputs

    def _register(self, det: Dict[str, Any]):
        bbox = det["bbox"]
        center = [(bbox[0] + bbox[2]) // 2, (bbox[1] + bbox[3]) // 2]
        self.tracks[self.next_id] = {
            "class": det["class"],
            "bbox": bbox,
            "center": center,
            "disappeared": 0,
            "history": [center],
            "timestamp": det["timestamp"]
        }
        self.next_id += 1

    def _update_track(self, tid: int, det: Dict[str, Any]):
        bbox = det["bbox"]
        center = [(bbox[0] + bbox[2]) // 2, (bbox[1] + bbox[3]) // 2]
        track = self.tracks[tid]
        track["bbox"] = bbox
        track["center"] = center
        track["disappeared"] = 0
        track["history"].append(center)
        if len(track["history"]) > 10:
            track["history"].pop(0)
        track["timestamp"] = det["timestamp"]
