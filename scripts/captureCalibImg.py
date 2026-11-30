import numpy as np
import cv2
from pathlib import Path
from datetime import datetime

image_dest_path = Path(f"/Users/sreenathswaminathan/Desktop/Uni-Docs/Autonomous fahren kurs/CV Project/Room-Scan/data/calib_input")

cap = cv2.VideoCapture(0)

if not cap.isOpened():
    print("Cannot open USB camera")
    exit()

while True:
    ret, frame = cap.read()

    if not ret:
        print("Cannot read camera frame")
        break

    cv2.imshow("USB Camera", frame)

    key = cv2.waitKey(1) & 0xFF

    if key == ord(' '):
        filename = image_dest_path / datetime.now().strftime(
           "image_%Y%m%d_%H%M%S_%f.jpg")
        cv2.imwrite(filename, frame)
        print(f"Saved: {filename}")

    elif key == ord('q'):
        break

cap.release()
cv2.destroyAllWindows()
