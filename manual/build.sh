#!/bin/bash
# build manual.html + julklocka-assembly.pdf (the booklet) and sheet.html + julklocka-sheet.pdf (the one printed page)
cd "$(dirname "$0")" && ~/Documents/keyboards/.venv-cad/bin/python make_manual.py || exit 1
for pair in manual:julklocka-assembly sheet:julklocka-sheet; do
  timeout 120 /snap/bin/chromium --headless=new --disable-gpu --no-pdf-header-footer \
    --print-to-pdf="$PWD/${pair#*:}.pdf" "file://$PWD/${pair%%:*}.html" 2>&1 | tail -1
done
