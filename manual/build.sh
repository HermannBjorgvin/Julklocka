#!/bin/bash
# build manual.html and julklocka-assembly.pdf
cd "$(dirname "$0")" && ~/Documents/keyboards/.venv-cad/bin/python make_manual.py && timeout 120 /snap/bin/chromium --headless=new --disable-gpu --no-pdf-header-footer \
  --print-to-pdf="$PWD/julklocka-assembly.pdf" "file://$PWD/manual.html" 2>&1 | tail -1
