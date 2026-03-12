# Setup Scripts

These scripts are intended to make the repository GitHub-friendly by recreating generated artifacts instead of committing them.

## Generated paths

- `envs/torch-rocm72`: local Python venv for ROCm PyTorch and Transformer Engine work
- `refs/GLSL-spec`: optional cloned Khronos GLSL reference repo
- `build/vulkan-coop-query`: compiled Vulkan test binaries and generated SPIR-V

## Scripts

- `install_ubuntu_packages.sh`: install Ubuntu packages for common and Vulkan development
- `create_torch_rocm_env.sh`: create the local ROCm PyTorch venv from the exact wheel URLs used here
- `install_transformer_engine.sh`: install Transformer Engine into the existing venv
- `fetch_glsl_spec.sh`: clone or update the GLSL reference repo
- `build_vulkan_examples.sh`: compile the Vulkan query/tests and generate SPIR-V into `build/`
- `cleanup_local_artifacts.sh`: delete regenerated local artifacts such as `envs/`, `build/`, cloned refs, and generated Vulkan binaries
- `render_logo_png.sh`: render `assets/logo.svg` to `assets/logo.png` using headless Chrome

## Typical flows

### Vulkan only

```bash
./setup/install_ubuntu_packages.sh common vulkan
./setup/build_vulkan_examples.sh
```

### PyTorch ROCm only

Assumes ROCm is already installed system-wide.

```bash
./setup/install_ubuntu_packages.sh common
./setup/create_torch_rocm_env.sh
```

### Transformer Engine on top of the PyTorch ROCm env

```bash
./setup/create_torch_rocm_env.sh
./setup/install_transformer_engine.sh
```

### Cleanup local generated artifacts

Dry run:

```bash
./setup/cleanup_local_artifacts.sh
```

Actual deletion:

```bash
./setup/cleanup_local_artifacts.sh --yes
```
