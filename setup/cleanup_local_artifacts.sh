#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

targets=(
  "${repo_root}/envs"
  "${repo_root}/refs/GLSL-spec"
  "${repo_root}/build"
  "${repo_root}/vulkan-coop-query/coop_query"
  "${repo_root}/vulkan-coop-query/run_coopmat_fp16"
  "${repo_root}/vulkan-coop-query/run_coopmat_int8"
  "${repo_root}/vulkan-coop-query/coopmat_fp16.spv"
  "${repo_root}/vulkan-coop-query/coopmat_int8.spv"
  "${repo_root}/scripts/__pycache__"
)

mode="dry-run"
if [[ "${1:-}" == "--yes" ]]; then
  mode="delete"
elif [[ $# -gt 0 ]]; then
  echo "usage: $0 [--yes]" >&2
  exit 2
fi

echo "cleanup mode: ${mode}"
echo "repo root: ${repo_root}"
echo

found_any=0
for target in "${targets[@]}"; do
  if [[ -e "${target}" ]]; then
    found_any=1
    if [[ "${mode}" == "dry-run" ]]; then
      echo "would remove ${target}"
    else
      rm -rf -- "${target}"
      echo "removed ${target}"
    fi
  fi
done

if [[ "${found_any}" -eq 0 ]]; then
  echo "no generated artifacts found"
fi

if [[ "${mode}" == "dry-run" ]]; then
  echo
  echo "rerun with --yes to actually delete these generated artifacts"
fi
