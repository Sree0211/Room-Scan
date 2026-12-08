
#include "CalibHandler.h"

#include <opencv2/aruco.hpp>
#include <opencv2/aruco/charuco.hpp>
#include <opencv2/calib3d.hpp>
#include <opencv2/imgcodecs.hpp>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>
#include <cctype>

namespace
{
    rs::CalibrationResult makeFailure(const std::string& message)
    {
        rs::CalibrationResult result;
        result.message = message;
        return result;
    }

    bool isImageFile(const std::filesystem::path& path)
    {
        std::string extension = path.extension().string();

        std::transform(extension.begin(), extension.end(), extension.begin(),[](unsigned char character)
        {
            return static_cast<char>(std::tolower(character));
        });

        return extension == ".png" || extension == ".jpg" || extension == ".jpeg"
            || extension == ".bmp" || extension == ".tif" || extension == ".tiff";
    }
}

namespace rs
{
    CalibHandler::CalibHandler(CalibrationConfig config)
        : m_calibCfg(std::move(config))
    {
    }

    CalibrationResult CalibHandler::calibrate(const std::string& imageDirectory)
    {
        namespace fs = std::filesystem;

        try
        {
            const fs::path directory(imageDirectory);

            if (!fs::exists(directory) || !fs::is_directory(directory))
            {
                return makeFailure( "Calibration image directory does not exist: " + imageDirectory);
            }

            std::vector<fs::path> imagePaths;

            for (const auto& entry : fs::directory_iterator(directory))
            {
                if (entry.is_regular_file() && isImageFile(entry.path()))
                {
                    imagePaths.push_back(entry.path());
                }
            }

            std::sort(imagePaths.begin(), imagePaths.end());

            if (imagePaths.empty())
            {
                return makeFailure("No calibration images found.");
            }

            const auto dictionary = cv::aruco::getPredefinedDictionary(m_calibCfg.dictionary);
            const cv::aruco::CharucoBoard board(
                m_calibCfg.boardSize,
                m_calibCfg.squareLength,
                m_calibCfg.markerLength,
                dictionary);

#ifdef DEBUG_
            const auto chessboardCorners = board.getChessboardCorners();
            for(std::size_t i = 0; i < chessboardCorners.size(); ++i){
                const auto& point = chessboardCorners[i];
                std::cout << "ChArUco ID: "<<i << " -> 3D point: ("<<point.x <<" ,"<< point.y
                    <<" ," << point.z << ")\n";
            }
#endif

            cv::aruco::DetectorParameters detectorParams;

            if (m_calibCfg.refineCorners)
            {
                detectorParams.cornerRefinementMethod = cv::aruco::CORNER_REFINE_SUBPIX;
            }

            cv::aruco::CharucoDetector detector(
                board,
                cv::aruco::CharucoParameters(),
                detectorParams);

            std::vector<std::vector<cv::Point3f>> objectPoints;
            std::vector<std::vector<cv::Point2f>> imagePoints;

            CalibrationResult result;

            for (const auto& imagePath : imagePaths)
            {
                const cv::Mat image = cv::imread(imagePath.string(), cv::IMREAD_COLOR);

                if (image.empty())
                {
                    return makeFailure("Could not load calibration image: " + imagePath.string());
                }

                if (result.imageSize.empty())
                {
                    result.imageSize = image.size();
                }
                else if (image.size() != result.imageSize)
                {
                    return makeFailure("Calibration images have inconsistent dimensions: " 
                        + imagePath.string());
                }

                std::vector<cv::Point2f> charucoCorners;
                std::vector<int> charucoIds;

                detector.detectBoard(
                    image,
                    charucoCorners,
                    charucoIds);

                CalibrationViewResult view;
                view.imgPath = imagePath.string();
                view.detectedCorners = static_cast<int>(charucoCorners.size());

                if (view.detectedCorners < m_calibCfg.minCornersPerImage)
                {
                    continue;
                }

                std::vector<cv::Point3f> viewObjectPoints;
                std::vector<cv::Point2f> viewImagePoints;

                board.matchImagePoints(
                    charucoCorners,
                    charucoIds,
                    viewObjectPoints,
                    viewImagePoints);

                if (viewObjectPoints.empty() || viewObjectPoints.size() != viewImagePoints.size())
                {
                    continue;
                }

                objectPoints.push_back(std::move(viewObjectPoints));
                imagePoints.push_back(std::move(viewImagePoints));
                result.views.push_back(std::move(view));
            }

            if (static_cast<int>(result.views.size()) < m_calibCfg.minImageCount)
            {
                return makeFailure(
                    "Not enough valid calibration images. Accepted "
                    + std::to_string(result.views.size())
                    + ", required "
                    + std::to_string(m_calibCfg.minImageCount));
            }

            std::vector<cv::Mat> rotationVectors;
            std::vector<cv::Mat> translationVectors;

            const double rms = cv::calibrateCamera(
                objectPoints,
                imagePoints,
                result.imageSize,
                result.cameraMatrix,
                result.distortedCoefficients,
                rotationVectors,
                translationVectors);

            if (!std::isfinite(rms) || result.cameraMatrix.empty() 
                || result.distortedCoefficients.empty())
            {
                return makeFailure("Camera calibration produced invalid results.");
            }

            double totalSquaredError = 0.0;
            std::size_t totalPointCount = 0;

            for (std::size_t i = 0; i < objectPoints.size(); ++i)
            {
                std::vector<cv::Point2f> projectedPoints;

                cv::projectPoints(
                    objectPoints[i],
                    rotationVectors[i],
                    translationVectors[i],
                    result.cameraMatrix,
                    result.distortedCoefficients,
                    projectedPoints);

                if (projectedPoints.size() != imagePoints[i].size() || projectedPoints.empty())
                {
                    return makeFailure("Could not calculate reprojection error.");
                }

                double squaredError = 0.0;

                for (std::size_t j = 0; j < projectedPoints.size(); ++j)
                {
                    const cv::Point2f difference = imagePoints[i][j] - projectedPoints[j];
                    squaredError += difference.dot(difference);
                }

                const std::size_t pointCount = projectedPoints.size();

                result.views[i].reprojError = static_cast<float>( 
                    std::sqrt(squaredError / (2.0 * pointCount)));

                totalSquaredError += squaredError;
                totalPointCount += pointCount;
            }

            if (totalPointCount == 0)
            {
                return makeFailure("No calibration points were available.");
            }

            const double calculatedRms = std::sqrt(totalSquaredError / (2.0 * totalPointCount));

            result.rmsReprojErrorPx = static_cast<float>(calculatedRms);
            result.success = true;
            result.message = "Camera calibration completed successfully.";

            return result;
        }
        catch (const cv::Exception& exception)
        {
            return makeFailure("OpenCV calibration error: " + std::string(exception.what()));
        }
        catch (const std::exception& exception)
        {
            return makeFailure("Calibration error: " + std::string(exception.what()));
        }
    }

    bool CalibHandler::saveResult(const CalibrationResult& result, const std::string& outputPath,
        std::string& errorMessage) const
    {
        if (!result.success)
        {
            errorMessage = "Cannot save an unsuccessful calibration.";
            return false;
        }

        try
        {
            cv::FileStorage storage(outputPath, cv::FileStorage::WRITE);

            if (!storage.isOpened())
            {
                errorMessage = "Could not open calibration output file: " + outputPath;
                return false;
            }

            storage << "image_width" << result.imageSize.width;
            storage << "image_height" << result.imageSize.height;
            storage << "camera_matrix" << result.cameraMatrix;
            storage << "distortion_coefficients" << result.distortedCoefficients;
            storage << "rms_reprojection_error_px" << result.rmsReprojErrorPx;
            storage << "board_width" << m_calibCfg.boardSize.width;
            storage << "board_height" << m_calibCfg.boardSize.height;
            storage << "square_length_m" << m_calibCfg.squareLength;
            storage << "marker_length_m" << m_calibCfg.markerLength;
            storage << "dictionary" << static_cast<int>(m_calibCfg.dictionary);
            storage << "accepted_image_count" << static_cast<int>(result.views.size());

            storage << "views" << "[";

            for (const auto& view : result.views)
            {
                storage << "{";
                storage << "image" << view.imgPath;
                storage << "detected_corners" << view.detectedCorners;
                storage << "reprojection_error_px" << view.reprojError;
                storage << "}";
            }

            storage << "]";
            storage.release();

            errorMessage.clear();
            return true;
        }
        catch (const cv::Exception& exception)
        {
            errorMessage = exception.what();
            return false;
        }
    }
}
