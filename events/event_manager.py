from typing import Dict, Any, List

class EventManager:
    def __init__(self):
        self.events_log = []
        self.detected_classes = set()

    def format_timestamp(self, seconds: float) -> str:
        minutes = int(seconds) // 60
        secs = int(seconds) % 60
        centiseconds = int((seconds - int(seconds)) * 100)
        return f"[{minutes:02d}:{secs:02d}.{centiseconds:02d}]"

    def process_detection(self, class_name: str, timestamp: float) -> List[str]:
        """
        Logs initial detection of any class.
        """
        logs = []
        upper_class = class_name.upper()
        if upper_class not in self.detected_classes:
            self.detected_classes.add(upper_class)
            log_str = f"{self.format_timestamp(timestamp)} {upper_class} detected"
            print(log_str)
            logs.append(log_str)
            self.events_log.append(log_str)
        return logs

    def process_event(self, event: Dict[str, Any]) -> List[str]:
        """
        Logs high-level goal and foul events.
        """
        logs = []
        event_type = event.get("event", "UNKNOWN")
        timestamp = event.get("timestamp", 0.0)
        ts_str = self.format_timestamp(timestamp)
        
        if event_type == "GOAL":
            log_str = f"{ts_str} GOAL DETECTED"
        elif event_type == "POTENTIAL_FOUL":
            log_str = f"{ts_str} POTENTIAL FOUL"
        else:
            log_str = f"{ts_str} {event_type}"
            
        print(log_str)
        logs.append(log_str)
        self.events_log.append(log_str)
        return logs
