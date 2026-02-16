#!/usr/bin/env bash
OMIM_PATH="${OMIM_PATH:-$(dirname "$0")/../..}"
source "$OMIM_PATH/tools/unix/helper_python_runner.sh"
$PYTHON_RUN "$OMIM_PATH/tools/python/generate_desktop_ui_strings.py"
