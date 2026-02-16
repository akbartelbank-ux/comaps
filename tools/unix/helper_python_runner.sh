#!/usr/bin/env bash
#
# Sets PYTHON_RUN for running Python scripts with dependency resolution.
# Usage:
#   source tools/unix/helper_python_runner.sh
#   $PYTHON_RUN script.py [args...]

OMIM_ROOT="${OMIM_PATH:-$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)}"
VENV_DIR="$OMIM_ROOT/.venv"

if [ -n "${PYTHON_RUN:-}" ]; then
  : # already set
elif command -v uv > /dev/null 2>&1; then
  PYTHON_RUN="uv run"
else
  if [ ! -x "$VENV_DIR/bin/python3" ]; then
    echo "No uv found. Creating $VENV_DIR..."
    python3 -m venv "$VENV_DIR"
    "$VENV_DIR/bin/pip" install --quiet "protobuf<3.21"
  fi
  PYTHON_RUN="$VENV_DIR/bin/python3"
fi
