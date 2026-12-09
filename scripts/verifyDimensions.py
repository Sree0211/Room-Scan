from pathlib import Path
import cv2

folder = Path("data/calib_input")

target_width = 1280
target_height = 800

for path in sorted(folder.iterdir()):
    if path.suffix.lower() not in {
        ".png", ".jpeg", ".jpg", ".bmp"
    }:
        continue

    image = cv2.imread(str(path))

    if image is not None:
        print(f"{path.name}: {image.shape[1]} x {image.shape[0]}")

    height, width = image.shape[:2]

    if width != target_width or height != target_height:
        resized = cv2.resize(
            image,
            (target_width, target_height),
            interpolation=cv2.INTER_AREA
        )

        cv2.imwrite(str(path), resized)

        print(f"Resized: {path.name} ({width}x{height} -> 1280x800)")
    else:
        print(f"Already correct: {path.name} (1280x800)")