#ifndef CALIBRESULT_H
#define CALIBRESULT_H

#include <opencv2/core.hpp>

#include <string>
#include <vector>

namespace rs
{
    struct CalibrationViewResult
    {
        std::string imgPath;
        int detectedCorners = 0;
        float reprojError = 0.0f;
    };

    struct CalibrationResult
    {
        bool success = false;
        std::string message;

        cv::Size imageSize;

        cv::Mat cameraMatrix;
        cv::Mat distortedCoefficients;

        float rmsReprojErrorPx = 0.0f;
        std::vector<CalibrationViewResult> views;
    };

}   // namespace rs


#endif