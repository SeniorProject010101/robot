#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
docker compose build ros
if [[ ${1:-} != build ]]; then
  docker compose run --rm --no-deps ros bash
fi
