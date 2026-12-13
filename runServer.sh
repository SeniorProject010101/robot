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

"${compose[@]}" build ros
"${compose[@]}" up -d --force-recreate
if ! "${compose[@]}" exec -T rosbridge python3 check_bridge.py; then
  "${compose[@]}" logs --tail 50
  "${compose[@]}" down
  exit 1
fi

echo 'Driver ready. Use the Pi address on your phone’s Wi-Fi network:'
ip -o -4 addr show scope global | awk '$2 !~ /^(docker|br-|veth)/ {split($4,a,"/"); print $2, "ws://" a[1] ":9090"}'
echo 'Run ./stopServer.sh to stop.'
