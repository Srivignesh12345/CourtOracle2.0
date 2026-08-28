import os
import cv2
import numpy as np
from config.config import VIDEO_PATH, OUTPUT_VIDEO_PATH, OUTPUT_DIR
from detection.detector import ObjectDetector
from tracking.tracker import ObjectTracker
from events.goal_detector import GoalDetector
from events.foul_detector import FoulDetector
from events.event_manager import EventManager
from visualization.overlay import VideoOverlay
from robot.robot_controller import RobotController

def create_dummy_video(path: str, num_frames: int = 250, fps: float = 30.0, width: int = 1280, height: int = 720):
    """
    Creates a simple placeholder video if no input video is available.
    """
    os.makedirs(os.path.dirname(path), exist_ok=True)
    fourcc = cv2.VideoWriter_fourcc(*'mp4v')
    out = cv2.VideoWriter(path, fourcc, fps, (width, height))
    for i in range(num_frames):
        # Draw a basic basketball court background
        frame = np.zeros((height, width, 3), dtype=np.uint8)
        # Background lines (court)
        cv2.rectangle(frame, (50, 50), (width - 50, height - 50), (100, 100, 100), 2)
        # Center line
        cv2.line(frame, (width // 2, 50), (width // 2, height - 50), (100, 100, 100), 2)
        # Center circle
        cv2.circle(frame, (width // 2, height // 2), 100, (100, 100, 100), 2)
        out.write(frame)
    out.release()
    print(f"Created synthetic test video at {path}")

def main():
    # Ensure directories exist
    os.makedirs(os.path.dirname(VIDEO_PATH), exist_ok=True)
    os.makedirs(OUTPUT_DIR, exist_ok=True)

    # Check for input video
    if not os.path.exists(VIDEO_PATH):
        print(f"Input video not found at {VIDEO_PATH}. Generating synthetic test video...")
        create_dummy_video(VIDEO_PATH)

    # Initialize modules
    detector = ObjectDetector()
    tracker = ObjectTracker()
    goal_detector = GoalDetector()
    foul_detector = FoulDetector()
    event_manager = EventManager()
    overlay = VideoOverlay()
    
    # Initialize robot controller (optional - for hardware integration)
    robot = None
    try:
        robot = RobotController(port='COM3', baudrate=115200)
        if robot.connect():
            robot.start_telemetry()
            print("Robot controller connected successfully")
        else:
            print("Robot controller not connected - running in simulation mode")
            robot = None
    except Exception as e:
        print(f"Robot controller initialization failed: {e}")
        robot = None

    # Open video capture
    cap = cv2.VideoCapture(VIDEO_PATH)
    if not cap.isOpened():
        print(f"Error: Could not open video file {VIDEO_PATH}")
        return

    fps = cap.get(cv2.CAP_PROP_FPS)
    if fps == 0:
        fps = 30.0
    width = int(cap.get(cv2.CAP_PROP_FRAME_WIDTH))
    height = int(cap.get(cv2.CAP_PROP_FRAME_HEIGHT))
    
    # Video Writer
    fourcc = cv2.VideoWriter_fourcc(*'mp4v')
    out = cv2.VideoWriter(OUTPUT_VIDEO_PATH, fourcc, fps, (width, height))

    print("\n--- Starting CourtOracle Event Processing ---")
    
    frame_id = 0
    active_event = None
    event_display_counter = 0

    while cap.isOpened():
        ret, frame = cap.read()
        if not ret:
            break

        timestamp = frame_id / fps

        # 1. Detection
        detections = detector.detect(frame, frame_id, fps)

        # 2. Tracking
        tracked_objects = tracker.update(detections)

        # Log new class detections
        for obj in tracked_objects:
            event_manager.process_detection(obj["class"], timestamp)

        # 3. Goal Logic
        goal_event = goal_detector.update(tracked_objects, timestamp)
        if goal_event:
            event_manager.process_event(goal_event)
            active_event = goal_event
            event_display_counter = 30  # Display event for 30 frames (~1s)

        # 4. Foul Logic
        foul_event = foul_detector.update(tracked_objects, timestamp)
        if foul_event:
            event_manager.process_event(foul_event)
            active_event = foul_event
            event_display_counter = 30

        # Decrement event display counter
        if event_display_counter > 0:
            event_display_counter -= 1
            if event_display_counter == 0:
                active_event = None

        # 5. Live Overlay
        annotated_frame = overlay.draw(frame, tracked_objects, active_event, timestamp)
        out.write(annotated_frame)

        frame_id += 1

    cap.release()
    out.release()
    
    # Cleanup robot connection
    if robot:
        robot.disconnect()
    
    print("--- Event Processing Finished ---")
    print(f"Annotated output saved to: {OUTPUT_VIDEO_PATH}\n")

if __name__ == "__main__":
    main()
