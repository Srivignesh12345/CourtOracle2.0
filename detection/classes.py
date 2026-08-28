from config.config import CLASS_MAP

CLASSES = list(CLASS_MAP.values())

def get_class_name(class_id: int) -> str:
    return CLASS_MAP.get(class_id, "unknown")
