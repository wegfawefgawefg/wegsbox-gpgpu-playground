#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
html_path="${repo_root}/.github/assets/logo-render.html"
png_path="${repo_root}/.github/assets/logo.png"

if ! command -v google-chrome >/dev/null 2>&1; then
  echo "missing google-chrome" >&2
  echo "this script renders the PNG using headless Chrome" >&2
  exit 1
fi

google-chrome \
  --headless \
  --disable-gpu \
  --hide-scrollbars \
  --window-size=960,960 \
  --screenshot="${png_path}" \
  "file://${html_path}"

echo "rendered ${png_path}"
