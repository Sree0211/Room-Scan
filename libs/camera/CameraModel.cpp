
#include "CameraModel.h"

#include <opencv2/calib3d.hpp>

#include <cmath>
#include <exception>
#include <vector>

namespace rs
{
    bool CameraModel::load(const std::string& calibrationPath, std::string& errorMessage)
    {
        m_isValid = false;
        m_cameraMatrix.release();
        m_distortionCoefficients.release();
        m_imageSize = {};

        try
        {
            cv::FileStorage storage(calibrationPath, cv::FileStorage::READ);

            if (!storage.isOpened())
            {
                errorMessage = "Could not open calibration file: " + calibrationPath;
                return false;
            }

            int imageWidth = 0;
            int imageHeight = 0;

            cv::Mat cameraMatrix;
            cv::Mat distortionCoefficients;

            storage["image_width"] >> imageWidth;
            storage["image_height"] >> imageHeight;
            storage["camera_matrix"] >> cameraMatrix;
            storage["distortion_coefficients"] >> distortionCoefficients;

            storage.release();

            if (imageWidth <= 0 || imageHeight <= 0)
            {
                errorMessage = "Invalid calibration image dimensions.";
                return false;
            }

            if (cameraMatrix.rows != 3 || cameraMatrix.cols != 3)
            {
                errorMessage = "Camera matrix must be 3 x 3.";
                return false;
            }

            if (distortionCoefficients.empty())
            {
                errorMessage = "Distortion coefficients are missing.";
                return false;
            }

            const int coefficientCount = static_cast<int>(distortionCoefficients.total());

            if (coefficientCount != 4
                && coefficientCount != 5
                && coefficientCount != 8
                && coefficientCount != 12
                && coefficientCount != 14)
            {
                errorMessage = "Unsupported distortion coefficient count.";
                return false;
            }

            cameraMatrix.convertTo(cameraMatrix, CV_64F);
            distortionCoefficients = distortionCoefficients.reshape(1, 1);
            distortionCoefficients.convertTo(distortionCoefficients, CV_64F);

            if (!cv::checkRange(cameraMatrix) || !cv::checkRange(distortionCoefficients))
            {
                errorMessage = "Calibration contains non-finite values.";
                return false;
            }

            const double fx = cameraMatrix.at<double>(0, 0);
            const double fy = cameraMatrix.at<double>(1, 1);
            const double cx = cameraMatrix.at<double>(0, 2);
            const double cy = cameraMatrix.at<double>(1, 2);

            if (fx <= 0.0 || fy <= 0.0
                || !std::isfinite(cx) || !std::isfinite(cy))
            {
                errorMessage = "Invalid camera intrinsic parameters.";
                return false;
            }

            if (std::abs(cameraMatrix.at<double>(2, 0)) > 1e-9
                || std::abs(cameraMatrix.at<double>(2, 1)) > 1e-9
                || std::abs(cameraMatrix.at<double>(2, 2) - 1.0) > 1e-9)
            {
                errorMessage = "Invalid camera matrix final row.";
                return false;
            }

            m_cameraMatrix = cameraMatrix;
            m_distortionCoefficients = distortionCoefficients;
            m_imageSize = cv::Size(imageWidth, imageHeight);
            m_isValid = true;

            errorMessage.clear();
            return true;
        }
        catch (const cv::Exception& exception)
        {
            errorMessage =
                "OpenCV calibration loading error: "
                + std::string(exception.what());
            return false;
        }
        catch (const std::exception& exception)
        {
            errorMessage =
                "Calibration loading error: "
                + std::string(exception.what());
            return false;
        }
    }

    bool CameraModel::projectPoint(
        const cv::Point3f& point,
        cv::Point2f& pixel,
        std::string& errorMessage) const
    {
        if (!m_isValid)
        {
            errorMessage = "Camera model is not loaded.";
            return false;
        }

        if (!std::isfinite(point.x)
            || !std::isfinite(point.y)
            || !std::isfinite(point.z)
            || point.z <= 0.0f)
        {
            errorMessage = "Invalid 3D point in camera coordinates.";
            return false;
        }

        try
        {
            const std::vector<cv::Point3f> objectPoints{point};
            std::vector<cv::Point2f> imagePoints;

            cv::projectPoints(
                objectPoints,
                cv::Vec3d(0.0, 0.0, 0.0),
                cv::Vec3d(0.0, 0.0, 0.0),
                m_cameraMatrix,
                m_distortionCoefficients,
                imagePoints);

            if (imagePoints.size() != 1)
            {
                errorMessage = "Could not project 3D point.";
                return false;
            }

            pixel = imagePoints.front();
            errorMessage.clear();
            return true;
        }
        catch (const cv::Exception& exception)
        {
            errorMessage = exception.what();
            return false;
        }
    }

    bool CameraModel::undistortPoint(
        const cv::Point2f& distortedPixel,
        cv::Point2f& undistortedPixel,
        std::string& errorMessage) const
    {
        if (!m_isValid)
        {
            errorMessage = "Camera model is not loaded.";
            return false;
        }

        if (!std::isfinite(distortedPixel.x)
            || !std::isfinite(distortedPixel.y))
        {
            errorMessage = "Invalid image point.";
            return false;
        }

        try
        {
            const std::vector<cv::Point2f> inputPoints{
                distortedPixel
            };

            std::vector<cv::Point2f> outputPoints;

            cv::undistortPoints(
                inputPoints,
                outputPoints,
                m_cameraMatrix,
                m_distortionCoefficients,
                cv::noArray(),
                m_cameraMatrix);

            if (outputPoints.size() != 1)
            {
                errorMessage = "Could not undistort image point.";
                return false;
            }

            undistortedPixel = outputPoints.front();
            errorMessage.clear();
            return true;
        }
        catch (const cv::Exception& exception)
        {
            errorMessage = exception.what();
            return false;
        }
    }

    bool CameraModel::isValid() const noexcept
    {
        return m_isValid;
    }

    const cv::Mat& CameraModel::cameraMatrix() const noexcept
    {
        return m_cameraMatrix;
    }

    const cv::Mat& CameraModel::distortionCoefficients() const noexcept
    {
        return m_distortionCoefficients;
    }

    cv::Size CameraModel::imageSize() const noexcept
    {
        return m_imageSize;
    }
}
