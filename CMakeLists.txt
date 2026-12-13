cmake_minimum_required(VERSION 3.8)
project(car_core)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(std_srvs REQUIRED)

add_executable(driver src/drive/driver.cpp src/configuration/config.cpp)
ament_target_dependencies(
  driver
  "std_srvs"
  "rclcpp"
  "geometry_msgs"
)
target_link_libraries(driver lgpio)

add_executable(teleop src/car_core/teleop.cpp src/configuration/config.cpp)
ament_target_dependencies(
  teleop
  "rclcpp"
  "geometry_msgs"
)

install(TARGETS driver teleop DESTINATION lib/${PROJECT_NAME})

ament_package()
