#ifndef POSE3D_H
#define POSE3D_H

#include <Eigen/Geometry>
#include <opencv2/core.hpp>
#include <opencv2/calib3d.hpp>

#include <vector>

namespace rs
{

// Representing relationships between 2 coordinate frames
// Transform points from child coordinate system to parent 
// T_parent_child

struct Pose3d
{
    Eigen::Quaterniond rotation = Eigen::Quaterniond::Identity(); // q
    Eigen::Vector3d translation = Eigen::Vector3d::Zero(); // t

    Eigen::Vector3d transformPoint(const Eigen::Vector3d& pointInChild) const
    {
        return rotation * pointInChild + translation; // q * p + t
    }

    Eigen::Matrix4d toMatrix() const
    {
        // Helper for forward transformation matrix (not sure if its needed)
        Eigen::Matrix4d T;
        Eigen::Matrix3d R = rotation.toRotationMatrix();

        T.block<3,3>(0,0) = R;
        T.block<3,1>(0,3) = translation;
        T.row(3) << 0.0, 0.0, 0.0, 1.0;

        return T;
    }

    Pose3d inverse() const
    {
        // Returns T_child_parent - Maps points from parent to child
        Pose3d po;

        po.rotation = rotation.inverse();
        po.translation = -(po.rotation * translation);
        
        return po;
    }

    Pose3d operator *(const Pose3d& B) const
    {
        // Transformation multiplication of Pose from B -> A and C -> B
        // T_a_b * T_b_c = T_a_c
        // qab*qbc = qac, tac = qab*tbc + tab (after derivation)
        
        Pose3d res;
        res.rotation = this->rotation * B.rotation;
        res.translation = this->rotation * B.translation + this->translation;
        res.rotation.normalize();
        return res;
    }

    static Pose3d fromRvecTvec(const cv::Mat& rvec, const cv::Mat& tvec)
    {
        CV_Assert(!rvec.empty() && !tvec.empty());
        CV_Assert(rvec.total() == 3 && tvec.total() == 3);

        Pose3d res;
        Eigen::Matrix3d R_eigen;
        cv::Mat R_cv(3, 3, CV_64F);

        cv::Rodrigues(rvec, R_cv);
        
        for (int row = 0; row < 3; ++row)
        {
            for (int col = 0; col < 3; ++col)
            {
                R_eigen(row, col) = R_cv.at<double>(row, col);
            }
        }

        Eigen::Quaterniond q(R_eigen);
        res.rotation = q;
        res.rotation.normalize();

        res.translation(0) = tvec.at<double>(0,0);
        res.translation(1) = tvec.at<double>(1,0);
        res.translation(2) = tvec.at<double>(2,0);

        return res;
    }
    
    static std::pair<cv::Mat, cv::Mat> toRvecTvec(const Pose3d& T)
    {
        std::pair<cv::Mat, cv::Mat> RvecTvec;
        cv::Mat R_cv(3, 3, CV_64F), r_vec(3, 1, CV_64F), t_vec(3, 1, CV_64F);
        
        Eigen::Matrix3d R_eigen = T.rotation.toRotationMatrix();
        
        for (int row = 0; row < 3; ++row)
        {
            for (int col = 0; col < 3; ++col)
            {
                R_cv.at<double>(row, col) = R_eigen(row, col);
            }
        }

        cv::Rodrigues(R_cv, r_vec);

        t_vec.at<double>(0,0) = T.translation(0);
        t_vec.at<double>(1,0) = T.translation(1);
        t_vec.at<double>(2,0) = T.translation(2);

        RvecTvec.first  = r_vec;
        RvecTvec.second = t_vec;

        return RvecTvec;
    }
};

} // namespace rs


#endif