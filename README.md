# GPGPU

ROCm, PyTorch ROCm, Vulkan cooperative-matrix, and FP8 experiments for the RX 9070 XT.

## Docs

- Main docs index: `/home/vega/Coding/GPGPU/docs/README.md`
- Current system state: `/home/vega/Coding/GPGPU/docs/SYSTEM_STATE.md`
- Experiment history: `/home/vega/Coding/GPGPU/docs/EXPERIMENT_LOG.md`
- FP8 summary: `/home/vega/Coding/GPGPU/docs/FP8_FINDINGS.md`
- Contribution targets: `/home/vega/Coding/GPGPU/docs/CONTRIBUTION_PLAN.md`
- Dependencies and bootstrap: `/home/vega/Coding/GPGPU/docs/DEPENDENCIES.md`

## GitHub-Friendly Artifacts

This repository is set up so that large/generated artifacts can stay local and be recreated:

- `envs/` is ignored
- `refs/GLSL-spec/` is ignored
- `build/` is ignored
- compiled Vulkan binaries and `.spv` files are ignored

Use the component setup scripts in `/home/vega/Coding/GPGPU/setup` to recreate only the parts you care about.
If you want to reclaim local disk space later, use `/home/vega/Coding/GPGPU/setup/cleanup_local_artifacts.sh`.

## Layout

- `setup`: component bootstrap scripts for Vulkan, PyTorch ROCm, and Transformer Engine
- `docs`: setup notes, findings, contribution plans, and issue drafts
- `envs/torch-rocm72`: test venv with ROCm PyTorch wheels
- `vulkan-coop-query`: Vulkan cooperative-matrix query and sample programs
- `refs/GLSL-spec`: Khronos GLSL reference repo used for extension syntax
- `scripts/fp8_probe.py`: quick ROCm/PyTorch FP8 capability probe
- `scripts/matmul_bench.py`: fp16/bf16/fp8 matmul benchmark with multi-size and CSV support
- `scripts/te_probe.py`: Transformer Engine ROCm/PyTorch probe

## Run

```bash
/home/vega/Coding/GPGPU/envs/torch-rocm72/bin/python /home/vega/Coding/GPGPU/scripts/fp8_probe.py
```

```bash
/home/vega/Coding/GPGPU/envs/torch-rocm72/bin/python /home/vega/Coding/GPGPU/scripts/matmul_bench.py --size 2048 --iters 10
```

```bash
/home/vega/Coding/GPGPU/envs/torch-rocm72/bin/python /home/vega/Coding/GPGPU/scripts/matmul_bench.py --sizes 1024,2048,4096 --iters 10 --csv /home/vega/Coding/GPGPU/results/matmul.csv
```

```bash
/home/vega/Coding/GPGPU/envs/torch-rocm72/bin/python /home/vega/Coding/GPGPU/scripts/te_probe.py
```

Current result on the RX 9070 XT: the TE PyTorch frontend imports after building the `transformer_engine_torch` wheel, but FP8 execution is gated with `Device arch gfx94x or gfx95x required for FP8 execution.`

```bash
/home/vega/Coding/GPGPU/vulkan-coop-query/coop_query
/home/vega/Coding/GPGPU/vulkan-coop-query/run_coopmat_fp16
/home/vega/Coding/GPGPU/vulkan-coop-query/run_coopmat_int8
```
