# System State

This document captures the current known-good machine state after bringing up the RX 9070 XT on Ubuntu 24.04.

## Host summary

- User: `vega`
- Project root: `/home/vega/Coding/GPGPU`
- OS: Ubuntu 24.04.4 LTS
- Kernel: `6.17.0-14-generic`
- Motherboard: MSI `X670E GAMING PLUS WIFI (MS-7E16)`
- CPU: AMD Ryzen 9 9950X
- dGPU: AMD Radeon RX 9070 XT
- PCI ID: `1002:7550`
- ROCm agent name: `gfx1201`

## Graphics and compute state

- The RX 9070 XT is the only active AMD VGA device after disabling the iGPU in BIOS.
- The kernel driver in use is `amdgpu`.
- Vulkan is working through Mesa RADV.
- ROCm is working and enumerates the RX 9070 XT correctly.

### Current kernel and PCI state

Command:

```bash
uname -r
lspci -nnk | sed -n '/VGA compatible controller/,+5p'
```

Observed output:

```text
6.17.0-14-generic
03:00.0 VGA compatible controller [0300]: Advanced Micro Devices, Inc. [AMD/ATI] Device [1002:7550] (rev c0)
        Subsystem: Sapphire Technology Limited Device [1da2:e489]
        Kernel driver in use: amdgpu
        Kernel modules: amdgpu
03:00.1 Audio device [0403]: Advanced Micro Devices, Inc. [AMD/ATI] Device [1002:ab40]
```

### Current ROCm state

Command:

```bash
/opt/rocm/bin/rocminfo
```

Key observations:

- ROCm runtime is loaded.
- GPU agent is `gfx1201`.
- Marketing name is `AMD Radeon RX 9070 XT`.
- The card reports:
  - `Compute Unit: 64`
  - `Fast F16 Operation: TRUE`
  - `Max Clock Freq. (MHz): 2520`

### Current Vulkan state

Command:

```bash
vulkaninfo --summary
```

Key observations:

- `GPU0 = AMD Radeon RX 9070 XT (RADV GFX1201)`
- Vulkan API version reported by the device: `1.4.318`
- RADV / Mesa version:
  - driver: `radv`
  - driver info: `Mesa 25.2.8-0ubuntu0.24.04.1`

## Installed software used in this project

- ROCm 7.2 from AMD’s Ubuntu 24.04 repository
- PyTorch ROCm wheel stack in the local venv:
  - `torch 2.10.0+rocm7.2.0.gitb6ee5fde`
  - `torchvision 0.25.0+rocm7.2.0.git82df5f59`
  - `triton 3.6.0+rocm7.2.0.gitba5c1517`
- Transformer Engine packages in the local venv:
  - `transformer_engine 2.4.0`
  - `transformer_engine_rocm 2.4.0`
  - `transformer_engine_torch 2.4.0`
  - `einops 0.8.2`

## Project layout

- `envs/torch-rocm72`: local ROCm PyTorch environment
- `scripts/fp8_probe.py`: probe FP8 dtypes and `_scaled_mm`
- `scripts/matmul_bench.py`: multi-size benchmark with CSV output
- `scripts/te_probe.py`: Transformer Engine ROCm/PyTorch probe
- `vulkan-coop-query`: Vulkan cooperative-matrix capability query and test programs
- `results/matmul.csv`: current saved benchmark output

## Stability notes

- The stock Ubuntu 24.04 kernel did not initialize the discrete GPU correctly.
- Upgrading to the Ubuntu 24.04 HWE kernel fixed discrete GPU bring-up.
- Disabling the integrated GPU in BIOS simplified ROCm enumeration and avoided the known ROCm iGPU caveat.
