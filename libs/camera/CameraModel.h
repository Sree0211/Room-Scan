
#ifndef RS_CAMERA_MODEL_H
#define RS_CAMERA_MODEL_H

#include <opencv2/core.hpp>

#include <string>

namespace rs
{
    class CameraModel
    {
    public:
        bool load(const std::string& calibrationPath,std::string& errorMessage);

        bool projectPoint(const cv::Point3f& point, cv::Point2f& pixel,std::string& errorMessage) const;
        bool undistortPoint(
            const cv::Point2f& distortedPixel,
            cv::Point2f& undistortedPixel,
            std::string& errorMessage) const;

        // Helpers
        bool isValid() const noexcept;
        const cv::Mat& cameraMatrix() const noexcept;
        const cv::Mat& distortionCoefficients() const noexcept;
        cv::Size imageSize() const noexcept;

    private:
        cv::Mat m_cameraMatrix;
        cv::Mat m_distortionCoefficients;
        cv::Size m_imageSize;
        bool m_isValid = false;
    };
}

#endif
