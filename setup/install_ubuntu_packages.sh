#!/usr/bin/env bash
set -euo pipefail

if [[ $# -eq 0 ]]; then
  echo "usage: $0 common [vulkan] | vulkan | all" >&2
  exit 2
fi

sudo_cmd=()
if [[ ${EUID} -ne 0 ]]; then
  sudo_cmd=(sudo)
fi

declare -a packages=()
for component in "$@"; do
  case "${component}" in
    common)
      packages+=(build-essential ca-certificates curl git pkg-config python3.12 python3.12-venv)
      ;;
    vulkan)
      packages+=(glslang-tools libvulkan-dev mesa-vulkan-drivers spirv-tools vulkan-tools)
      ;;
    all)
      packages+=(
        build-essential
        ca-certificates
        curl
        git
        glslang-tools
        libvulkan-dev
        mesa-vulkan-drivers
        pkg-config
        python3.12
        python3.12-venv
        spirv-tools
        vulkan-tools
      )
      ;;
    *)
      echo "unknown component: ${component}" >&2
      exit 2
      ;;
  esac
done

mapfile -t unique_packages < <(printf '%s\n' "${packages[@]}" | awk '!seen[$0]++')

"${sudo_cmd[@]}" apt-get update
"${sudo_cmd[@]}" apt-get install -y "${unique_packages[@]}"
