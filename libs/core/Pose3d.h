#ifndef POSE3D_H
#define POSE3D_H

#include <Eigen/Geometry>

namespace rs
{

// Transform points from child coordinate system to parent.
// T_parent, T_child

// need to add pose composition, inverse transforms later

struct Pose3d
{
    Eigen::Quaterniond rotation = Eigen:Quaterniond::Identity(); // q
    Eigen::Vector3f translation = Eigen::Vector3f::Zero(); // t
    
    Eigen::Vector3f transformPoint(const Eigen::Vector3f& pointInChild) const
    {
        return rotation * pointCount + translation; // q * p + t
    }

    Eigen::Matrix4f inverse(const Eigen::Matrix3f&) const
    {
        Eigen::Matrix4f T;
        auto val = (-1 * rotation.inverse()) * translation;

        T.block<4,1>(0,0) = rotation;
        
        // T.block<
    }

    // Eigen::
};

} // namespace rs


#endif