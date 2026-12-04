
#include "CalibHandler.h"

#include <iomanip>
#include <iostream>

int main(int argc, char* argv[])
{
    if (argc < 2 || argc > 3)
    {
        std::cerr << "Run: rs_calibrate <image_directory> [output_yaml]\n";
        return 1;
    }

    const std::string imageDirectory = argv[1];
    const std::string outputPath = argc == 3 ? argv[2] : "calib.yaml";

    rs::CalibrationConfig config;
    rs::CalibHandler calibration(config);

    const rs::CalibrationResult result = calibration.calibrate(imageDirectory);
    if (!result.success)
    {
        std::cerr << "Calibration failed: " << result.message << '\n';
        return 1;
    }

    std::string errorMessage;
    if (!calibration.saveResult(result, outputPath, errorMessage))
    {
        std::cerr << "Could not save calibration: " << errorMessage << '\n';
        return 1;
    }

    std::cout << "Calibration successful\n";
    std::cout << "Image size: " << result.imageSize.width << " x " << result.imageSize.height << '\n';
    std::cout << "Accepted images: " << result.views.size() << '\n';
    
    std::cout << std::fixed << std::setprecision(4);

    std::cout << "Reprojection RMS: " << result.rmsReprojErrorPx << " px\n";
    std::cout << "\nCamera matrix:\n" << result.cameraMatrix << '\n';
    std::cout << "\nDistortion coefficients:\n" << result.distortedCoefficients << '\n';
    std::cout << "\nCalibration saved to: " << outputPath << '\n';

    return 0;
}
