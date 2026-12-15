#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
compose=(docker compose -f compose.yaml -f compose.pi.yaml)

docker compose version >/dev/null
for device in /dev/gpiochip0 /sys/class/pwm/pwmchip0/export; do
  if [[ ! -e "$device" ]]; then
    echo "Missing $device. Check the Pi GPIO and PWM configuration." >&2
    exit 1
  fi
done

show_diagnostics() {
  "${compose[@]}" ps -a || true
  # A container being removed must not hide logs from the other services.
  for id in $("${compose[@]}" ps -aq ros rosbridge); do
    docker inspect --format '{{.Name}} {{.State.Status}} exit={{.State.ExitCode}} {{.State.Error}}' "$id" || continue
    docker logs --tail 50 "$id" || continue
  done
}

# Keep image builds and container creation out of systemd's restart loop.
if ! "${compose[@]}" start; then
  echo 'Compose start failed. Check the existing ROS containers below.' >&2
  show_diagnostics
  exit 1
fi

echo 'Checking /driver through rosbridge...'
if ! "${compose[@]}" exec -T rosbridge python3 check_bridge.py; then
  echo 'Driver check failed. Stopping services and keeping logs.' >&2
  show_diagnostics
  "${compose[@]}" stop
  exit 1
fi

echo 'Driver ready. Use the Pi address on your phone’s Wi-Fi network:'
ip -o -4 addr show scope global | awk '$2 !~ /^(docker|br-|veth)/ {split($4,a,"/"); print $2, "ws://" a[1] ":9090"}' || true
echo "Starting camera server..."
exec python3 "$HOME/picamera2-examples/examples/mjpeg_server.py"
