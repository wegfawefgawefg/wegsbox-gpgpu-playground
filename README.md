<p align="center">
  <img src=".github/assets/logo.png" alt="wegsbox-gpgpu-playground logo" width="240">
</p>

# wegsbox-gpgpu-playground

ROCm, PyTorch ROCm, Vulkan cooperative-matrix, and FP8 experiments for the RX 9070 XT.

## Docs

- Main docs index: [docs/README.md](docs/README.md)
- Current system state: [docs/SYSTEM_STATE.md](docs/SYSTEM_STATE.md)
- Experiment history: [docs/EXPERIMENT_LOG.md](docs/EXPERIMENT_LOG.md)
- FP8 summary: [docs/FP8_FINDINGS.md](docs/FP8_FINDINGS.md)
- Contribution targets: [docs/CONTRIBUTION_PLAN.md](docs/CONTRIBUTION_PLAN.md)
- Dependencies and bootstrap: [docs/DEPENDENCIES.md](docs/DEPENDENCIES.md)

## GitHub-Friendly Artifacts

This repository is set up so that large/generated artifacts can stay local and be recreated:

- `envs/` is ignored
- `refs/GLSL-spec/` is ignored
- `build/` is ignored
- compiled Vulkan binaries and `.spv` files are ignored

Use the component setup scripts in [`setup/`](setup/) to recreate only the parts you care about.
If you want to reclaim local disk space later, use [`setup/cleanup_local_artifacts.sh`](setup/cleanup_local_artifacts.sh).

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
./envs/torch-rocm72/bin/python ./scripts/fp8_probe.py
```

```bash
./envs/torch-rocm72/bin/python ./scripts/matmul_bench.py --size 2048 --iters 10
```

```bash
./envs/torch-rocm72/bin/python ./scripts/matmul_bench.py --sizes 1024,2048,4096 --iters 10 --csv ./results/matmul.csv
```

```bash
./envs/torch-rocm72/bin/python ./scripts/te_probe.py
```

Current result on the RX 9070 XT: the TE PyTorch frontend imports after building the `transformer_engine_torch` wheel, but FP8 execution is gated with `Device arch gfx94x or gfx95x required for FP8 execution.`

```bash
./build/vulkan-coop-query/coop_query
./build/vulkan-coop-query/run_coopmat_fp16
./build/vulkan-coop-query/run_coopmat_int8
```
