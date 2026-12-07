# Eigen 
find_package(Eigen3 CONFIG REQUIRED)

# Opencv - loading only required libs
find_package(OpenCV CONFIG REQUIRED COMPONENTS
    core
    imgproc
    imgcodecs
    calib3d
    aruco 
    highgui
    videoio
)

# Threads
find_package(Threads REQUIRED)

# Ceres
find_package(Ceres CONFIG REQUIRED)
