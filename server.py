"""
ESP32-CAM Local Object Detection Server
----------------------------------------
Receives JPEG images (multipart/form-data) from ESP32-CAM,
runs YOLOv8 detection, draws boxes with OpenCV, and serves
a live-updating web page — same UI style as before, but 100%
local, no cloud API / API key needed.

A fast "/preview" endpoint receives frequent low-overhead frames
from the ESP32 (no YOLO run on these) purely so you can see what
the camera is currently pointed at on the dashboard — aim it,
then press the physical button for a full detection.

Install once:
    pip install flask ultralytics opencv-python

Run:
    python server.py

Then find your PC's local IP (ipconfig / ifconfig) and put it
in the ESP32 firmware's `serverIP` variable.
"""

from flask import Flask, request, Response
from ultralytics import YOLO
import cv2
import numpy as np
import json
import time

app = Flask(__name__)

# yolov8s.pt = "small" model — more accurate than the default yolov8n (nano),
# still fast enough for CPU inference. Downloads automatically on first run (~22MB).
model = YOLO("yolov8s.pt")

# In-memory storage of the latest annotated image + result
last_jpeg = None
last_result = json.dumps({"message": "No detection yet. Press the button on the ESP32-CAM."})

# In-memory storage of the latest raw preview frame (no YOLO, just for aiming)
last_preview_jpeg = None
last_preview_time = None


@app.route("/detect", methods=["POST"])
def detect():
    global last_jpeg, last_result

    if "imageFile" not in request.files:
        return "No image received", 400

    file = request.files["imageFile"]
    img_bytes = np.frombuffer(file.read(), dtype=np.uint8)
    frame = cv2.imdecode(img_bytes, cv2.IMREAD_COLOR)

    if frame is None:
        return "Could not decode image", 400

    # Run YOLOv8 inference — lower confidence threshold (0.25) so marginal
    # detections still show up; trade-off is slightly more false positives.
    results = model(frame, conf=0.25, verbose=False)[0]

    detections = []
    for box in results.boxes:
        x1, y1, x2, y2 = map(int, box.xyxy[0])
        conf = float(box.conf[0])
        cls_id = int(box.cls[0])
        label = model.names[cls_id]

        detections.append({
            "class": label,
            "confidence": round(conf, 2),
            "box": [x1, y1, x2, y2]
        })

        # Draw box + label with OpenCV
        cv2.rectangle(frame, (x1, y1), (x2, y2), (0, 255, 0), 2)
        text = f"{label} {conf:.2f}"
        cv2.putText(frame, text, (x1, max(y1 - 10, 15)),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.6, (0, 255, 0), 2)

    # Encode annotated frame back to JPEG for the web page
    _, buffer = cv2.imencode(".jpg", frame)
    last_jpeg = buffer.tobytes()

    result_dict = {
        "detection_count": len(detections),
        "detections": detections,
        "timestamp": time.strftime("%H:%M:%S")
    }
    last_result = json.dumps(result_dict)

    print(f"[{result_dict['timestamp']}] Detected {len(detections)} object(s): "
          f"{[d['class'] for d in detections]}")

    return last_result, 200, {"Content-Type": "application/json"}


@app.route("/preview", methods=["POST"])
def preview():
    """Receives frequent raw frames from the ESP32 (no YOLO run here) —
    used only to show a near-live camera view for aiming."""
    global last_preview_jpeg, last_preview_time

    if "imageFile" not in request.files:
        return "No image received", 400

    last_preview_jpeg = request.files["imageFile"].read()
    last_preview_time = time.strftime("%H:%M:%S")

    return "OK", 200


@app.route("/preview.jpg")
def preview_image():
    if last_preview_jpeg is None:
        return "No preview yet", 404
    return Response(last_preview_jpeg, mimetype="image/jpeg")


@app.route("/last.jpg")
def last_image():
    if last_jpeg is None:
        return "No image yet", 404
    return Response(last_jpeg, mimetype="image/jpeg")


@app.route("/result")
def result():
    return Response(last_result, mimetype="application/json")


@app.route("/")
def index():
    html = """
    <!DOCTYPE html><html><head>
    <meta name='viewport' content='width=device-width,initial-scale=1'>
    <title>ESP32-CAM Object Detection (Local YOLOv8)</title>
    <style>
    body{background:#111;color:#eee;font-family:sans-serif;text-align:center;margin:0;padding:16px;}
    h2{margin:8px 0;}
    .row{display:flex;gap:16px;justify-content:center;flex-wrap:wrap;margin-top:10px;}
    .col{flex:1;min-width:280px;max-width:500px;}
    img{max-width:100%;border-radius:8px;margin-top:6px;}
    #preview{border:2px solid #0f8;}
    #cam{border:1px solid #333;}
    pre{background:#1c1c1c;padding:12px;border-radius:8px;text-align:left;
    white-space:pre-wrap;word-break:break-word;font-size:13px;color:#0f0;}
    p.hint{color:#999;font-size:13px;}
    h3{margin-bottom:2px;}
    .tag{font-size:11px;color:#888;}
    </style>
    <script>
    function refreshResult(){
      var img=document.getElementById('cam');
      img.src='/last.jpg?t='+Date.now();
      fetch('/result').then(r=>r.text()).then(t=>{
        document.getElementById('res').innerText=t;
      });
    }
    function refreshPreview(){
      var pimg=document.getElementById('preview');
      pimg.src='/preview.jpg?t='+Date.now();
    }
    setInterval(refreshResult, 2000);
    setInterval(refreshPreview, 500);
    </script>
    </head><body onload='refreshResult(); refreshPreview();'>
    <h2>ESP32-CAM Object Detection (Local YOLOv8 + OpenCV)</h2>
    <p class='hint'>Use the live preview to aim the camera, then press the button on the board for full detection.</p>

    <div class="row">
      <div class="col">
        <h3>Live Preview <span class="tag">(aim here — updates twice a second)</span></h3>
        <img id='preview' src='/preview.jpg'>
      </div>
      <div class="col">
        <h3>Last Detection Result <span class="tag">(after button press)</span></h3>
        <img id='cam' src='/last.jpg'>
      </div>
    </div>

    <h3>Detection Result (JSON)</h3>
    <pre id='res'>Loading...</pre>
    </body></html>
    """
    return html


if __name__ == "__main__":
    # host="0.0.0.0" makes it reachable from the ESP32 over the local network
    app.run(host="0.0.0.0", port=5000, debug=False)
