import os

# Paths
BASE_DIR = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MODEL_PATH = os.path.join(BASE_DIR, "models", "best.pt")
VIDEO_PATH = os.path.join(BASE_DIR, "videos", "test.mp4")
OUTPUT_DIR = os.path.join(BASE_DIR, "output")
OUTPUT_VIDEO_PATH = os.path.join(OUTPUT_DIR, "output.mp4")

# Detection Settings
CONFIDENCE_THRESHOLD = 0.4
IOU_THRESHOLD = 0.45

# Class index configurations (mapping YOLO output classes to index/name)
# Adjust these based on the actual classes in best.pt
CLASS_MAP = {
    0: "player",
    1: "referee",
    2: "basketball",
    3: "hoop"
}

# Goal Detection Settings
# Distance in pixels relative to hoop bounding box to check ball interaction
GOAL_HOOP_BUFFER = 100 
GOAL_MIN_FRAMES_IN_ZONE = 3

# Foul Detection Settings
# Distance in pixels between players to consider proximity
FOUL_PROXIMITY_THRESHOLD = 80
# Sudden speed change threshold (pixels per frame) to flag sudden disturbance
FOUL_VELOCITY_CHANGE_THRESHOLD = 3
# Time window in frames for tracking sequence events
FOUL_SEQUENCE_WINDOW = 30
