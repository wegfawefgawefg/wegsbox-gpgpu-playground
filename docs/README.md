# GPGPU Docs

This folder collects the local machine state, experiment history, findings, and upstream contribution plans for the RX 9070 XT bring-up and FP8 work.

## Documents

- `SYSTEM_STATE.md`: current machine, driver, ROCm, Vulkan, and project-layout state
- `EXPERIMENT_LOG.md`: chronological record of what was tried and what happened
- `FP8_FINDINGS.md`: focused summary of current FP8 behavior across PyTorch, ROCm, Vulkan, and Transformer Engine
- `AI_UPSCALING_NOTES.md`: notes on AMD FSR / AI upscaling and what is realistic on this Linux Vulkan setup
- `CONTRIBUTION_PLAN.md`: concrete upstream targets for improving the stack
- `DEPENDENCIES.md`: generated artifacts, bootstrap assumptions, and per-component rebuild flows
- `ISSUE_DRAFT_PYTORCH_FP8.md`: draft issue for PyTorch ROCm FP8 matmul dispatch gaps
- `ISSUE_DRAFT_TRANSFORMER_ENGINE_GFX1201.md`: draft issue for ROCm Transformer Engine gfx1201 support/gating
- `ISSUE_DRAFT_RADV_VULKAN_FP8.md`: draft issue for RADV Vulkan FP8 cooperative-matrix exposure

## Key local artifacts

- project root: `/home/vega/Coding/GPGPU`
- PyTorch ROCm env: `/home/vega/Coding/GPGPU/envs/torch-rocm72`
- scripts: `/home/vega/Coding/GPGPU/scripts`
- Vulkan probes: `/home/vega/Coding/GPGPU/vulkan-coop-query`
- benchmark CSV: `/home/vega/Coding/GPGPU/results/matmul.csv`

## Quick commands

```bash
/home/vega/Coding/GPGPU/envs/torch-rocm72/bin/python /home/vega/Coding/GPGPU/scripts/fp8_probe.py
```

```bash
/home/vega/Coding/GPGPU/envs/torch-rocm72/bin/python /home/vega/Coding/GPGPU/scripts/matmul_bench.py --sizes 1024,2048,4096 --iters 10 --csv /home/vega/Coding/GPGPU/results/matmul.csv
```

```bash
env CPLUS_INCLUDE_PATH=/opt/rocm/include CPATH=/opt/rocm/include ROCM_PATH=/opt/rocm HIP_PATH=/opt/rocm /home/vega/Coding/GPGPU/envs/torch-rocm72/bin/python /home/vega/Coding/GPGPU/scripts/te_probe.py
```

```bash
/home/vega/Coding/GPGPU/vulkan-coop-query/coop_query
```
