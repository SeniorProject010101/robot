FROM ros:jazzy-ros-core

RUN apt-get update \
 && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
    g++ cmake make python3-colcon-common-extensions python3-websocket \
    ros-jazzy-ament-cmake ros-jazzy-rclcpp ros-jazzy-geometry-msgs \
    ros-jazzy-std-srvs ros-jazzy-rosbridge-suite liblgpio-dev \
 && rm -rf /var/lib/apt/lists/*

WORKDIR /robot
COPY CMakeLists.txt package.xml ./
COPY src/ src/
RUN . /opt/ros/jazzy/setup.sh && colcon build --cmake-args -DCMAKE_BUILD_TYPE=Release
COPY check_bridge.py ./
CMD ["/robot/install/car_core/lib/car_core/driver"]
