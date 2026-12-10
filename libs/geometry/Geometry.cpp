
#include "Geometry.h"

#include <cmath>

namespace rs
{

    std::optional<Eigen::Vector3d> triangulateRays(const Eigen::Vector3d& cameraDirection,
        const Eigen::Vector3d& laserOrigin, const Eigen::Vector3d& laserDirection,
        double maxGap)
    {
        constexpr double eps = 1e-10;

        // Validate inputs.
        if (!cameraDirection.allFinite() || !laserOrigin.allFinite() ||
            !laserDirection.allFinite() || !std::isfinite(maxGap) ||
            maxGap < 0.0)
        {
            return std::nullopt;
        }

        const double cameraNorm = cameraDirection.norm();
        const double laserNorm = laserDirection.norm();

        if (cameraNorm < eps || laserNorm < eps){
            return std::nullopt; 
        }

        // Normalize ray directions.
        const Eigen::Vector3d dc = cameraDirection.normalized();
        const Eigen::Vector3d dl = laserDirection.normalized();

        // Vector from laser origin to camera origin.
        const Eigen::Vector3d w = -laserOrigin;

        // Dot products.
        const double a = dc.dot(dc);
        const double b = dc.dot(dl);
        const double c = dl.dot(dl);
        const double d = dc.dot(w);
        const double e = dl.dot(w);

        // Check whether the rays are nearly parallel.
        const double denom = a * c - b * b;

        if (denom < eps){
            return std::nullopt;
        }
            
        // Closest-point parameters.
        const double s = (b * e - c * d) / denom;
        const double t = (a * e - b * d) / denom;

        // Both points must lie in front of their ray origins.
        if (s <= 0.0 || t <= 0.0){
            return std::nullopt;
        }

        // Closest points on the two rays.
        const Eigen::Vector3d p1 = s * dc;
        const Eigen::Vector3d p2 = laserOrigin + t * dl;

        // Reject excessive ray separation.
        const double gap = (p1 - p2).norm();

        if (gap > maxGap){
            return std::nullopt;
        }

        return (p1 + p2) * 0.5;
    }

}
