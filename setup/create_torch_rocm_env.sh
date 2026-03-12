#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
env_dir="${1:-${repo_root}/envs/torch-rocm72}"
python_bin="${PYTHON_BIN:-python3.12}"

torch_url="https://repo.radeon.com/rocm/manylinux/rocm-rel-7.2/torch-2.10.0%2Brocm7.2.0.lw.gitb6ee5fde-cp312-cp312-linux_x86_64.whl"
torchvision_url="https://repo.radeon.com/rocm/manylinux/rocm-rel-7.2/torchvision-0.25.0%2Brocm7.2.0.git82df5f59-cp312-cp312-linux_x86_64.whl"
triton_url="https://repo.radeon.com/rocm/manylinux/rocm-rel-7.2/triton-3.6.0%2Brocm7.2.0.gitba5c1517-cp312-cp312-linux_x86_64.whl"

if ! command -v "${python_bin}" >/dev/null 2>&1; then
  echo "missing interpreter: ${python_bin}" >&2
  echo "install python3.12 and python3.12-venv first" >&2
  exit 1
fi

if ! command -v /opt/rocm/bin/rocminfo >/dev/null 2>&1; then
  echo "warning: /opt/rocm/bin/rocminfo not found; this script assumes ROCm is already installed system-wide" >&2
fi

"${python_bin}" -m venv "${env_dir}"
"${env_dir}/bin/python" -m pip install --upgrade pip setuptools wheel
"${env_dir}/bin/python" -m pip install "${torch_url}" "${torchvision_url}" "${triton_url}"

echo "created ${env_dir}"
