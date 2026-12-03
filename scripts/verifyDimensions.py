from pathlib import Path
import cv2

folder = Path("data/calib_input")

for path in sorted(folder.iterdir()):
    if path.suffix.lower() not in {
        ".png", ".jpeg", ".jpg", ".bmp"
    }:
        continue


    image = cv2.imread(str(path))

    if image is not None:
        print(f"{path.name}: {image.shape[1]} x {image.shape[0]}")