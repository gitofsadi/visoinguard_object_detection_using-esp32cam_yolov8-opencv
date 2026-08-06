# 🛡️ VisionGuard

## Real-Time Object Detection using ESP32-CAM, YOLOv8 & OpenCV

> A privacy-focused, self-hosted computer vision system that performs real-time object detection locally using **ESP32-CAM**, **YOLOv8**, **OpenCV**, and **Flask**—with **zero cloud dependency**.

![Python](https://img.shields.io/badge/Python-3.9+-3776AB?style=for-the-badge&logo=python&logoColor=white)
![YOLOv8](https://img.shields.io/badge/YOLO-v8-red?style=for-the-badge)
![ESP32-CAM](https://img.shields.io/badge/ESP32--CAM-00979D?style=for-the-badge)
![OpenCV](https://img.shields.io/badge/OpenCV-5C3EE8?style=for-the-badge&logo=opencv&logoColor=white)
![Flask](https://img.shields.io/badge/Flask-Web%20Server-black?style=for-the-badge&logo=flask)


# 📖 Overview

VisionGuard is a real-time embedded computer vision project that combines an ESP32-CAM, YOLOv8, OpenCV, and a Flask web server to perform object detection over a local WiFi network.

Unlike cloud-based object detection systems, VisionGuard keeps every stage of processing inside the local network, providing:

- 🔒 Better Privacy
- ⚡ Lower Latency
- 💰 Zero Cloud Cost
- 🌐 Offline Operation
- 🛠 Easy Customization



# ✨ Features

- 📷 ESP32-CAM Image Capture
- 📡 Local WiFi Image Transmission
- 🧠 YOLOv8 Object Detection
- 🖼 OpenCV Bounding Box Rendering
- 🌍 Flask-based Local Web Server
- 📊 Live Auto Refresh Dashboard
- 🔒 Privacy Focused
- ⚡ Low Latency
- ☁️ No Cloud API Required



# 🏗 System Architecture

               +----------------+
               |   ESP32-CAM    |
               +--------+-------+
                        |
                Capture Image
                        |
                        ▼
            Local WiFi (HTTP POST)
                        |
                        ▼
             Flask Python Server
                        |
                        ▼
              YOLOv8 Object Detection
                        |
                        ▼
          OpenCV Annotation & Rendering
                        |
                        ▼
          Live Local Web Dashboard


# ⚙️ Hardware Requirements

- ESP32-CAM (AI Thinker)
- FTDI USB-to-TTL Programmer
- Push Button
- Breadboard
- Jumper Wires
- USB Cable
- Windows Laptop / PC



# 💻 Software Requirements

- Arduino IDE
- Python 3.9+
- Flask
- OpenCV
- Ultralytics YOLOv8
- NumPy


# 📂 Project Structure

```
VisionGuard
│
├── esp32cam_yolo/
│   └── esp32cam_yolo.ino
│
├── server.py
├── schematic.html
├── yolov8n.pt
├── yolov8s.pt
│
├── assets/
│   ├── demo1.jpg
│   ├── demo2.jpg
│   ├── dashboard.png
│   └── hardware.jpg
│
└── README.md
```



# 🚀 Installation

## Clone Repository

```
git clone https://github.com/gitofsadi/visoinguard_object_detection_using-esp32cam_yolov8-opencv.git
```

Move into the project directory.

```
cd visoinguard_object_detection_using-esp32cam_yolov8-opencv
```

Install the required Python packages.

```
pip install flask ultralytics opencv-python numpy
```

Upload the ESP32 firmware.

```
esp32cam_yolo/esp32cam_yolo.ino
```

using Arduino IDE.

Finally, start the server.

```bash
python server.py
```

Open the local dashboard in your browser.


# 🔄 Workflow

1. ESP32-CAM captures an image.
2. Image is transmitted through Local WiFi.
3. Flask Server receives the image.
4. YOLOv8 detects objects.
5. OpenCV draws bounding boxes.
6. Detection result appears on the live dashboard.



# 📸 Demo

## Detection Result

> Replace this image with your own screenshot.

![Detection](assets/demo1.jpg)

---

## Live Dashboard

![Dashboard](assets/dashboard.png)


## Hardware Setup

![Hardware](assets/hardware.jpg)


# 💡 Applications

- Smart Security
- Home Surveillance
- Smart Classroom
- Industrial Monitoring
- Warehouse Monitoring
- IoT Applications
- Smart Office
- Embedded AI Projects


# 🚀 Future Improvements

- Multi-Camera Support
- Raspberry Pi Edge Deployment
- Motion Detection
- Detection History
- Mobile Application
- Cloud Synchronization (Optional)
- Smart Home Integration

# 🛠 Technologies Used

- ESP32-CAM
- Arduino IDE
- Python
- Flask
- OpenCV
- YOLOv8
- HTML
- CSS
- JavaScript


# 👨‍💻 Author

**Ahmed Sadi**

B.Sc. in Electrical & Electronic Engineering

Metropolitan University, Sylhet

GitHub: https://github.com/gitofsadi



# 📜 License

This project is developed for educational, research, and academic purposes.

## ⭐ If you like this project

Please consider giving this repository a **Star ⭐**.
