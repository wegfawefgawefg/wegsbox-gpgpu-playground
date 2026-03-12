# Draft Issue: ROCm Transformer Engine FP8 gated away from gfx1201 / Radeon RX 9070 XT

## Suggested title

`ROCm TransformerEngine: FP8 execution is gated to gfx94x/gfx95x and rejects gfx1201 (Radeon RX 9070 XT)`

## Suggested repo

- `ROCm/TransformerEngine`

## Draft body

### Summary

I am testing ROCm Transformer Engine on an AMD Radeon RX 9070 XT (`gfx1201`) under Ubuntu 24.04 with ROCm 7.2.

The PyTorch frontend can be built and imported locally, but FP8 execution fails immediately with:

```text
AssertionError: Device arch gfx94x or gfx95x required for FP8 execution.
```

I am filing this to clarify whether `gfx1201` is intended to be unsupported, experimental, or simply not enabled yet.

### Environment

- OS: Ubuntu 24.04.4 LTS
- Kernel: `6.17.0-14-generic`
- GPU: AMD Radeon RX 9070 XT
- ROCm agent: `gfx1201`
- ROCm: `7.2`
- torch: `2.10.0+rocm7.2.0.gitb6ee5fde`
- transformer_engine: `2.4.0`
- transformer_engine_rocm: `2.4.0`
- transformer_engine_torch: `2.4.0`

### Install notes

The common packages installed cleanly, but I needed to build/install the torch frontend package separately and export ROCm include paths so the build could find HIP headers:

```bash
env CPLUS_INCLUDE_PATH=/opt/rocm/include CPATH=/opt/rocm/include ROCM_PATH=/opt/rocm HIP_PATH=/opt/rocm python -m pip install --no-build-isolation --find-links https://repo.radeon.com/rocm/manylinux/rocm-rel-7.2/ https://repo.radeon.com/rocm/manylinux/rocm-rel-7.2/transformer_engine_torch-2.4.0.tar.gz einops
```

### Repro

```python
import torch
import transformer_engine.pytorch as te
from transformer_engine.common import recipe

print(torch.__version__)
print(torch.version.hip)
print(torch.cuda.is_available())
print(torch.cuda.get_device_name(0))

model = te.Linear(128, 128, bias=True).cuda()
inp = torch.randn((32, 128), device="cuda", dtype=torch.bfloat16)
fp8_recipe = recipe.DelayedScaling(margin=0, fp8_format=recipe.Format.E4M3)

with te.fp8_autocast(enabled=True, fp8_recipe=fp8_recipe):
    out = model(inp)

print(out.shape, out.dtype)
```

### Observed output

```text
torch 2.10.0+rocm7.2.0.gitb6ee5fde
hip 7.2.26015
cuda_is_available True
device0 AMD Radeon RX 9070 XT
te_linear_fp8_failed AssertionError: Device arch gfx94x or gfx95x required for FP8 execution.
```

### Request

Please clarify one of the following:

- Is `gfx1201` / RX 9070 XT intentionally unsupported for Transformer Engine FP8?
- Is support planned but not enabled yet?
- If it is unsupported, could the project document that clearly in install/runtime docs?

### Why this is worth clarifying

- This card already exposes usable FP8 paths elsewhere in the stack, for example PyTorch ROCm `torch._scaled_mm(...)`.
- The current failure mode looks like an explicit architecture gate rather than a deeper hardware impossibility.
- Clear support boundaries would help Radeon users avoid mistaking this for a packaging or local build problem.
