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

"${compose[@]}" build ros
if ! "${compose[@]}" up -d --no-build; then
  echo 'Compose startup failed. Checking container state.' >&2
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
python3 "$(find ~/picamera2-examples -name mjpeg_server.py -print -quit)"

echo "Camera is active and running too"
ip -o -4 addr show scope global | awk '$2 !~ /^(docker|br-|veth)/ {split($4,a,"/"); print $2, "ws://" a[1] ":9090"}'
echo 'Run ./stopServer.sh to stop.'
