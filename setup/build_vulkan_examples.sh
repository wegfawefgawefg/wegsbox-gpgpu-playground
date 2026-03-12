#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
src_dir="${repo_root}/vulkan-coop-query"
build_dir="${repo_root}/build/vulkan-coop-query"

mkdir -p "${build_dir}"

if ! command -v glslangValidator >/dev/null 2>&1; then
  echo "missing glslangValidator; install the vulkan package set first" >&2
  exit 1
fi

if ! command -v g++ >/dev/null 2>&1; then
  echo "missing g++; install build-essential first" >&2
  exit 1
fi

glslangValidator -V "${src_dir}/coopmat_fp16.comp" -o "${build_dir}/coopmat_fp16.spv"
glslangValidator -V "${src_dir}/coopmat_int8.comp" -o "${build_dir}/coopmat_int8.spv"

g++ -std=c++17 -O2 -Wall -Wextra -o "${build_dir}/coop_query" "${src_dir}/main.cpp" -lvulkan
g++ -std=c++17 -O2 -Wall -Wextra -o "${build_dir}/run_coopmat_fp16" "${src_dir}/run_coopmat_fp16.cpp" -lvulkan
g++ -std=c++17 -O2 -Wall -Wextra -o "${build_dir}/run_coopmat_int8" "${src_dir}/run_coopmat_int8.cpp" -lvulkan

echo "built Vulkan artifacts in ${build_dir}"
