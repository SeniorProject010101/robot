# Robot

Simple ROS 2 node for the car.

Build it with Docker:

```bash
./docker.sh build
```

Build and run the driver and rosbridge:

```bash
./runServer.sh
```

`runServer.sh` builds the image, starts rosbridge on port 9090, builds the ROS package,
and runs the driver. Set the mobile app's robot address to `ws://<pi-ip>:9090`.
`runServer.sh` is non-interactive so it can be used as a systemd service.

Run it:

```bash
docker compose exec ros bash
source /opt/ros/jazzy/setup.bash
source install/setup.bash
ros2 run car_core driver
```
