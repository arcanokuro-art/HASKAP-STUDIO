#!/usr/bin/env bash
set -euo pipefail

test_dir=$(mktemp -d)
trap 'rm -rf "$test_dir"' EXIT
cat > "$test_dir/asound.conf" <<CONFIG
pcm.!default {
    type file
    slave.pcm { type null }
    file "$test_dir/salida.raw"
    format raw
    hint { show on description "Haskap test output" }
}
CONFIG
ALSA_CONFIG_PATH="$test_dir/asound.conf" "$1" --device
python3 - "$test_dir/salida.raw" <<'PY'
from pathlib import Path
import sys

pcm = Path(sys.argv[1]).read_bytes()
if len(pcm) < 1000 or len(set(pcm)) < 10:
    raise SystemExit("La salida de audio debe contener una señal PCM de prueba")
print(f"Salida virtual ALSA: {len(pcm)} bytes PCM")
PY
