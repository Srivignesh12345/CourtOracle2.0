# ML Training and Deployment Workflow

## Dataset Overview

The project uses a basketball dataset from Roboflow with the following structure:
- **Training**: 4394 labeled images
- **Validation**: 1255 labeled images  
- **Test**: 628 labeled images
- **Classes**: 14 classes (basketball, goal, hoop, players, referee, rim)

**Current Status**: Labels are present but images need to be downloaded from Roboflow.

## Dataset Download

### Method 1: Roboflow CLI (Recommended)

```bash
pip install roboflow
```

Create a download script `download_dataset.py`:

```python
from roboflow import Roboflow

rf = Roboflow(api_key="YOUR_API_KEY")
project = rf.workspace("jananis-workspace-cyevr").project("basketball-and-rim-ihi8y")
dataset = project.version(2).download("yolov8")

# The dataset will be downloaded to ./basketball-and-rim-2
# Move the contents to the appropriate directories
```

### Method 2: Manual Download

1. Visit: https://universe.roboflow.com/jananis-workspace-cyevr/basketball-and-rim-ihi8y/dataset/2
2. Download the YOLOv8 format dataset
3. Extract and organize images to:
   - `train/images/`
   - `valid/images/`
   - `test/images/`

## YOLO Model Training

### Prerequisites

Ensure you have the required dependencies:
```bash
pip install ultralytics>=8.0.0 opencv-python>=4.7.0 numpy>=1.23.0
```

### Training Configuration

The current `data.yaml` has 14 classes:
```yaml
nc: 14
names: ['basketball', 'goal', 'hoop', 'op player 1', 'op player 2', 'op player 3', 'op player 5', 'player 1', 'player 2', 'player 3', 'player 4', 'player 5', 'referee', 'rim']
```

**Important**: The current `config/config.py` CLASS_MAP only has 4 classes. After training, update it to match the 14-class dataset.

### Training Script

Create `train_model.py`:

```python
from ultralytics import YOLO
import yaml

# Load a pre-trained YOLOv8 model
model = YOLO('yolov8n.pt')  # or yolov8s.pt, yolov8m.pt for larger models

# Train the model
results = model.train(
    data='data.yaml',
    epochs=100,
    imgsz=640,
    batch=16,
    device='0',  # GPU device, or 'cpu' for CPU training
    project='runs/train',
    name='basketball_detector',
    patience=20,  # Early stopping
    save=True,
    plots=True
)

# Validate the model
metrics = model.val()

# Export the best model
best_model = YOLO('runs/train/basketball_detector/weights/best.pt')
best_model.val()

# Copy best model to models directory
import shutil
import os
os.makedirs('models', exist_ok=True)
shutil.copy('runs/train/basketball_detector/weights/best.pt', 'models/best.pt')
print("Model saved to models/best.pt")
```

### Running Training

```bash
python train_model.py
```

## Model Evaluation

### Validation Metrics

After training, check the following metrics:
- **mAP50**: Mean Average Precision at IoU=0.5
- **mAP50-95**: Mean Average Precision across IoU thresholds
- **Precision**: Precision across all classes
- **Recall**: Recall across all classes

### Test Set Evaluation

```python
from ultralytics import YOLO

model = YOLO('models/best.pt')
metrics = model.val(split='test')
print(f"Test mAP50: {metrics.box.map50}")
print(f"Test mAP50-95: {metrics.box.map}")
```

## Model Deployment

### Deployment Checklist

1. **Model Placement**: Ensure `models/best.pt` exists in the project root
2. **Class Mapping**: Update `config/config.py` CLASS_MAP to match your trained classes
3. **Confidence Threshold**: Adjust `CONFIDENCE_THRESHOLD` in config based on validation results
4. **IOU Threshold**: Adjust `IOU_THRESHOLD` for NMS

### Updating Class Mapping

After training, run this to get the correct class mapping:

```python
from ultralytics import YOLO

model = YOLO('models/best.pt')
print("Class names:", model.names)

# Update config/config.py with the correct mapping
# Example:
# CLASS_MAP = {
#     0: "basketball",
#     1: "goal",
#     2: "hoop",
#     3: "op player 1",
#     ...
# }
```

Update `config/config.py`:
```python
CLASS_MAP = {
    0: "basketball",
    1: "goal",
    2: "hoop",
    3: "op player 1",
    4: "op player 2",
    5: "op player 3",
    6: "op player 5",
    7: "player 1",
    8: "player 2",
    9: "player 3",
    10: "player 4",
    11: "player 5",
    12: "referee",
    13: "rim"
}
```

## Inference Testing

Test the model with the existing detection system:

```bash
python main.py
```

The system will:
1. Load `models/best.pt` if available
2. Fall back to simulation mode if model not found
3. Process video and output annotated results

## Troubleshooting

### Dataset Issues
- **Missing images**: Download images from Roboflow
- **Label format mismatch**: Ensure labels are in YOLO format (class x_center y_center width height normalized)
- **Class count mismatch**: Update `nc` in `data.yaml` to match actual classes

### Training Issues
- **GPU memory error**: Reduce `batch` size or use smaller model (yolov8n)
- **Slow training**: Use GPU if available, or reduce `imgsz` or `epochs`
- **Poor accuracy**: Increase epochs, adjust learning rate, or use larger model

### Inference Issues
- **Model not loading**: Check `models/best.pt` exists and is valid
- **Wrong detections**: Update CLASS_MAP to match trained classes
- **Low confidence**: Lower `CONFIDENCE_THRESHOLD` in config

## Advanced Options

### Transfer Learning

For better performance with limited data:
```python
model = YOLO('yolov8n.pt')
results = model.train(
    data='data.yaml',
    epochs=200,
    imgsz=640,
    batch=16,
    pretrained=True,
    freeze=10  # Freeze first 10 layers
)
```

### Hyperparameter Tuning

```python
model.tune(
    data='data.yaml',
    epochs=50,
    iterations=300,
    optimizer='AdamW',
    plots=True,
    save=True
)
```

### Model Export

Export to different formats for deployment:
```python
model = YOLO('models/best.pt')
model.export(format='onnx')  # ONNX format
model.export(format='engine')  # TensorRT format
```
