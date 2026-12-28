#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
port="${1:-/dev/ttyUSB0}"
if fuser "$port" >/dev/null 2>&1; then
  echo "A porta está ocupada. Desconecte o Bekadrez no navegador e tente novamente."
  exit 1
fi
.venv/bin/pio run -d firmware -t upload --upload-port "$port"
.venv/bin/python firmware/test_usb.py "$port"
