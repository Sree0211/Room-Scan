#ifndef CALIBCONFIG_H
#define CALIBCONFIG_H

#include <opencv2/aruco.hpp>
#include <opencv2/core.hpp>

namespace rs
{
    struct CalibrationConfig
    {
        cv::Size boardSize{8, 6};   // ChArUco board used here
        
        // Dimensions in meters
        float squareLength = 0.030f;
        float markerLength = 0.022f;

        cv::aruco::PredefinedDictionaryType dictionary = cv::aruco::DICT_5X5_1000;

        int minImageCount = 15;
        int minCornersPerImage = 6;
        bool refineCorners = true;
    };
}   // namespace rs

#endif