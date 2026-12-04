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
    Eigen::Quaterniond rotation = Eigen:Quarterniond::Identity();
    Eigen::Vector3d translation = Eigen::Vector3d::Zero();
    
    Eigen::Vector3d transformPoint(const Eigen::Vector3d& pointInChild) const
    {
        return rotation * pointCount + translation;
    }
};

} // namespace rs


#endif