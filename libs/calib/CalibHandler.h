#ifndef CALIBHANDLER_H
#define CALIBHANDLER_H

#include "CalibConfig.h"
#include "CalibResult.h"

#include <string>
#include <utility>

namespace rs
{
    class CalibHandler
    {
    public:

        explicit CalibHandler(CalibrationConfig config = {});
        ~CalibHandler() = default;

        CalibrationResult calibrate(const std::string& imageDirectory);
        
        bool saveResult(
            const CalibrationResult& result,
            const std::string& outputPath,
            std::string& errorMessage) const;
            
    private:

        CalibrationConfig m_calibCfg;    
    };

}   // namespace rs

#endif