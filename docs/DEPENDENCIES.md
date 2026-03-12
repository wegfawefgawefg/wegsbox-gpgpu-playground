# Dependencies And Bootstrap

This repository is intended to be small enough for GitHub while still being reproducible on another machine.

The big idea is:

- keep source code, notes, and benchmark results in git
- regenerate virtual environments, cloned references, compiled binaries, and SPIR-V locally

## Generated artifacts that should not be committed

- `envs/`
- `refs/GLSL-spec/`
- `build/`
- compiled binaries under `vulkan-coop-query/`
- generated `.spv` files

These paths are ignored by `.gitignore`.

## Component split

### 1. Common Ubuntu packages

Script:

- `./setup/install_ubuntu_packages.sh common`

Installs:

- `build-essential`
- `ca-certificates`
- `curl`
- `git`
- `pkg-config`
- `python3.12`
- `python3.12-venv`

### 2. Vulkan work

Scripts:

- `./setup/install_ubuntu_packages.sh vulkan`
- `./setup/build_vulkan_examples.sh`
- optional: `./setup/fetch_glsl_spec.sh`

Installs:

- `glslang-tools`
- `libvulkan-dev`
- `mesa-vulkan-drivers`
- `spirv-tools`
- `vulkan-tools`

Generated artifacts:

- `build/vulkan-coop-query/coop_query`
- `build/vulkan-coop-query/run_coopmat_fp16`
- `build/vulkan-coop-query/run_coopmat_int8`
- `build/vulkan-coop-query/*.spv`

### 3. PyTorch ROCm work

Script:

- `./setup/create_torch_rocm_env.sh`

Assumptions:

- ROCm is already installed system-wide
- Python `3.12` is available

Direct wheel URLs used here:

- `torch-2.10.0+rocm7.2.0.lw.gitb6ee5fde`
- `torchvision-0.25.0+rocm7.2.0.git82df5f59`
- `triton-3.6.0+rocm7.2.0.gitba5c1517`

Generated artifact:

- `envs/torch-rocm72`

### 4. Transformer Engine work

Script:

- `./setup/install_transformer_engine.sh`

Assumptions:

- the PyTorch ROCm env already exists
- ROCm headers are available under `/opt/rocm/include`

Exact packages used here:

- `transformer_engine-2.4.0`
- `transformer_engine_rocm-2.4.0`
- `transformer_engine_torch-2.4.0.tar.gz`
- `einops==0.8.2`

Build note:

- `transformer_engine_torch` required exported ROCm include paths during install

Runtime note:

- local testing still hit `AssertionError: Device arch gfx94x or gfx95x required for FP8 execution.`

## ROCm system packages on the current working machine

This repository does not try to fully automate AMD’s apt repository setup, because that is system-level and can change over time.

The current machine that produced these results used:

- `/etc/apt/sources.list.d/rocm.list`
  - `deb [arch=amd64 signed-by=/etc/apt/keyrings/rocm.gpg] https://repo.radeon.com/rocm/apt/7.2 noble main`
  - `deb [arch=amd64,i386 signed-by=/etc/apt/keyrings/rocm.gpg] https://repo.radeon.com/graphics/7.2/ubuntu noble main`
- `/etc/apt/sources.list.d/amdgpu.list`
  - `deb [arch=amd64,i386 signed-by=/etc/apt/keyrings/rocm.gpg] https://repo.radeon.com/amdgpu/30.30/ubuntu noble main`

Relevant installed package versions on the current machine:

- `rocm 7.2.0.70200-43~24.04`
- `hipcc 1.1.1.70200-43~24.04`

## Suggested clone-and-rebuild flows

### Vulkan only

```bash
./setup/install_ubuntu_packages.sh common vulkan
./setup/build_vulkan_examples.sh
```

### PyTorch ROCm only

```bash
./setup/install_ubuntu_packages.sh common
./setup/create_torch_rocm_env.sh
```

### PyTorch ROCm plus Transformer Engine

```bash
./setup/install_ubuntu_packages.sh common
./setup/create_torch_rocm_env.sh
./setup/install_transformer_engine.sh
```

## Optional cleanup

If you want to reclaim local disk space after publishing or after validating the bootstrap scripts:

Dry run:

```bash
./setup/cleanup_local_artifacts.sh
```

Delete generated artifacts:

```bash
./setup/cleanup_local_artifacts.sh --yes
```

This removes only generated/local state, not the source code, docs, or saved benchmark CSV.
