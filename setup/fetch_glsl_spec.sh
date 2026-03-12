#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
target_dir="${1:-${repo_root}/refs/GLSL-spec}"
repo_url="https://github.com/KhronosGroup/GLSL.git"

if [[ -d "${target_dir}/.git" ]]; then
  git -C "${target_dir}" pull --ff-only
else
  mkdir -p "$(dirname "${target_dir}")"
  git clone "${repo_url}" "${target_dir}"
fi

echo "ready: ${target_dir}"
