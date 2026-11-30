#include "CalibHandler.h"

#include <opencv2/aruco/charuco.hpp>

std::vector<cv::Point3f> rs::CalibHandler::calculateObjectPoints() {
  
  std::vector<cv::Point3f> objPoints;
  const int y = m_calibCfg.boardSize.height();
  const int x = m_calibCfg.boardSize.width();

  for(int i = 0; i < y; ++i){
    for(int j = 0; j < x; ++j){
      
      objPoints.emplace_back(
        m_calibCfg.squareSizeMm * i,
        m_calibCfg.squareSizeMx * j,
        0.0f
      );
    }
  }
  
  return objPoints;
}



bool rs::CalibHandler::calculateImagePts(const std::vector<cv::Point3f> &objPts,
                                         std::vector<cv::Point2f> &imgPts) {
  return false;
}