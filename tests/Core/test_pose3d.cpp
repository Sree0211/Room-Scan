#include "Pose3d.h"

#include <gtest/gtest.h>

TEST (PoseDefinition, poseHandlerCheck)
{
    rs::Pose3d T;
    T.rotation = Eigen::Quaterniond(Eigen::AngleAxisd(0.4, Eigen::Vector3d::UnitZ()));
    T.translation = Eigen::Vector3d(1.0, 2.0, 3.0);

    Eigen::Vector3d p(0.1, 0.2, 0.3);

    // expect T.inverse().transformPoint(T.transformPoint(p)) almost p
    const Eigen::Vector3d p_result = T.inverse().transformPoint(T.transformPoint(p));
    EXPECT_LT((p_result - p).norm(), 1e-6);

    // expect (T * T.inverse()) close to identity
    rs::Pose3d res = T * T.inverse();
    const Eigen::Quaterniond identity = Eigen::Quaterniond::Identity();
    EXPECT_NEAR(std::abs(res.rotation.normalized().dot(identity)), 1.0, 1e-6);
    EXPECT_LT(res.translation.norm(), 1e-6);

    // expect (A * B).transformPoint(p) close to A.transformPoint(B.transformPoint(p))
    rs::Pose3d A, B;
    A.rotation = Eigen::Quaterniond(Eigen::AngleAxisd(0.3, Eigen::Vector3d::UnitX()));
    A.translation = Eigen::Vector3d(1.0, 0.0, 0.0);
    B.rotation = Eigen::Quaterniond(Eigen::AngleAxisd(0.5, Eigen::Vector3d::UnitY()));
    B.translation = Eigen::Vector3d(0.0, 2.0, 0.0);
    const rs::Pose3d C = A * B;
    EXPECT_LT((C.transformPoint(p) - A.transformPoint(B.transformPoint(p))).norm(), 1e-6);

    // Opencv test
    // expect fromRvecTvec(toRvecTvec(T)) close T
    cv::Mat rvec, tvec;
    auto output_cv = rs::Pose3d::toRvecTvec(T);
    rvec = output_cv.first;
    tvec = output_cv.second;
    const rs::Pose3d reconstructed = rs::Pose3d::fromRvecTvec(rvec, tvec);
    EXPECT_NEAR(std::abs(reconstructed.rotation.normalized().dot(T.rotation.normalized())),
        1.0, 1e-6
    );
    EXPECT_LT((reconstructed.translation - T.translation).norm(), 1e-6);
}