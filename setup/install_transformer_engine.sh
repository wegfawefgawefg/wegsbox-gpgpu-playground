#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
env_dir="${1:-${repo_root}/envs/torch-rocm72}"
python_bin="${env_dir}/bin/python"

te_url="https://repo.radeon.com/rocm/manylinux/rocm-rel-7.2/transformer_engine-2.4.0-py3-none-any.whl"
te_rocm_url="https://repo.radeon.com/rocm/manylinux/rocm-rel-7.2/transformer_engine_rocm-2.4.0-py3-none-manylinux_2_28_x86_64.whl"
te_torch_url="https://repo.radeon.com/rocm/manylinux/rocm-rel-7.2/transformer_engine_torch-2.4.0.tar.gz"

if [[ ! -x "${python_bin}" ]]; then
  echo "missing venv python: ${python_bin}" >&2
  echo "run ./setup/create_torch_rocm_env.sh first" >&2
  exit 1
fi

if [[ ! -f /opt/rocm/include/hip/hip_runtime_api.h ]]; then
  echo "missing /opt/rocm/include/hip/hip_runtime_api.h" >&2
  echo "install the system ROCm development packages first" >&2
  exit 1
fi

"${python_bin}" -m pip install --upgrade pip setuptools wheel
"${python_bin}" -m pip install "${te_url}" "${te_rocm_url}" "einops==0.8.2"

env \
  CPLUS_INCLUDE_PATH=/opt/rocm/include \
  CPATH=/opt/rocm/include \
  ROCM_PATH=/opt/rocm \
  HIP_PATH=/opt/rocm \
  "${python_bin}" -m pip install --no-build-isolation "${te_torch_url}"

echo "installed Transformer Engine packages into ${env_dir}"
echo "note: current runtime FP8 execution is still gated to gfx94x/gfx95x in local testing"
