# Phone control on the Raspberry Pi

Use a 64-bit Pi with Docker Engine, Compose v2 and permission to run Docker.
The driver expects GPIO chip 0, motor GPIOs 23/24/25 and an enabled hardware
PWM controller at /sys/class/pwm/pwmchip0, channel 0. Check the wiring and
Pi overlay against src/configuration/config.cpp. Keep the wheels raised for
the first test. Use a trusted Wi-Fi network because port 9090 accepts
unauthenticated rosbridge commands.

From this folder on the Pi run

```bash
./runServer.sh
```

The script builds the ROS 2 Jazzy image, starts the driver and rosbridge in
the background, verifies that /driver subscribes to /cmd_vel through rosapi,
and prints the Pi's addresses. Re-run after code changes. The driver container
runs privileged for GPIO and writable PWM sysfs. Only rosbridge publishes a
host port. To stop both containers run `./stopServer.sh`.

On the computer run `npm ci` once in mobile-app, then `npm start`. Open the QR
code in Expo Go and allow local network access. The phone defaults to
`ws://10.28.21.111:9090`. If the Pi has another address, enter its Wi-Fi IP
in the app and submit. Wait for **Connected**, hold an arrow briefly and
release. The camera requires a separate publisher.

If startup fails, read the driver and bridge logs printed by the script.
If the app stays disconnected, check that the phone can reach the Pi on
TCP 9090 and that the Wi-Fi allows connections between devices. To inspect
running services use `docker compose -f compose.yaml -f compose.pi.yaml logs -f`.
For a keyboard test on the Pi run `./testDrive.sh` with phone controls idle.

For development without hardware, `./docker.sh build` compiles the image
and `./docker.sh` opens a disposable shell in it.
