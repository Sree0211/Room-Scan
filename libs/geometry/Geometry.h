#ifndef GEOMETRY_H
#define GEOMETRY_H

#include <Eigen/Core>
#include <optional>

namespace rs
{
    // Finds the closest points between two rays and returns their midpoint(if the triangulation
    // is geometrically valid). All positions and directions must use the same coordinate frame.
    std::optional<Eigen::Vector3d> triangulateRays(const Eigen::Vector3d& cameraDirection,
        const Eigen::Vector3d& laserOrigin, const Eigen::Vector3d& laserDirection,
        double maxGap = 0.01
    );

}

#endif