#ifndef CALIBHANDLER_H
#define CALIBHANDLER_H

#include <opencv2/opencv.hpp>

#include <string>
#include <vector>
#include <memory>

namespace rs
{
    struct CalibrationConfig
        {
            cv::Size boardSize{8, 6};   // ChArUco board used here
            float squareSizeMm = 30.0f;
            float markerSizeMm = 23.0f;
            // Aruco dict 5x5 1000

            int minImageCount = 15;

            bool refineCorners = true;
        };
    
    class CalibHandler
    {
    public:

        explicit CalibHandler(const std::string& calibImgPath);
        ~CalibHandler();

        void setCalibConfig(const CalibrationConfig& calibCfg){ m_calibCfg = calibCfg; }
        
    private:

        // Calculate known world coordinates
        std::vector<cv::Point3f> calculateObjectPoints();

        // Calculate ChArUco markers
        bool detectCharucoCorners(const cv::Mat& img, cv::aruco::CharucoDetector& detector, cv::Mat& )
        
        bool calculateImagePts(const std::vector<cv::Point3f>& objPts, std::vector<cv::Point2f>& imgPts);
        
        std::vector<cv::Point3f> m_calibObjPoints;
        std::vector<cv::Point2f> m_calibImgPoints;
        CalibrationConfig m_calibCfg;
        
    };

}

#endif