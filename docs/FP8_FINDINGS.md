# FP8 Findings

This document summarizes the current FP8 situation on the RX 9070 XT (`gfx1201`) across the software stack.

## Bottom line

- FP8 capability exists on this machine.
- The useful FP8 path today is ROCm/PyTorch through `torch._scaled_mm(...)`.
- Plain high-level FP8 matmul in PyTorch is still missing.
- Transformer Engine FP8 is currently gated away from `gfx1201`.
- Vulkan exposes float8 shader support, but not FP8 cooperative-matrix combinations in the local RADV query results.

## Layer-by-layer view

### Kernel / base driver

Status:

- Good.

Why:

- `amdgpu` initializes the card correctly on the HWE kernel.
- ROCm and Vulkan both function on the RX 9070 XT.

Conclusion:

- The main FP8 limitations are not coming from the Linux kernel driver.

### ROCm runtime and low-level compute

Status:

- Good enough to expose real FP8 execution.

Evidence:

- ROCm enumerates `gfx1201`.
- HIP samples work.
- PyTorch `_scaled_mm(...)` succeeds on FP8 tensors and produces sensible output.

Conclusion:

- There is a real low-level FP8-capable path underneath the higher-level framework gaps.

### PyTorch ROCm

Status:

- Mixed.

What works:

- FP8 dtypes exist:
  - `float8_e4m3fn`
  - `float8_e4m3fnuz`
  - `float8_e5m2`
  - `float8_e5m2fnuz`
- FP8 tensors can be created on GPU.
- `_scaled_mm(...)` works.

What does not work:

- Plain FP8 `a @ b`
- By extension, the usual `mm/addmm/linear` path is not there yet for this configuration.

Exact failure:

```text
NotImplementedError: "addmm_cuda" not implemented for 'Float8_e4m3fn'
```

Conclusion:

- This looks like framework integration / dispatch lag, not lack of hardware capability.

### Transformer Engine ROCm

Status:

- Buildable, importable, but currently blocked for FP8 on this card.

What works:

- `transformer_engine`
- `transformer_engine_rocm`
- `transformer_engine_torch` can be built and installed locally
- `transformer_engine.pytorch` imports

What fails:

- FP8 execution on `gfx1201`

Exact failure:

```text
AssertionError: Device arch gfx94x or gfx95x required for FP8 execution.
```

Conclusion:

- This is an explicit architecture gate, not just an unresolved build issue.

### Vulkan / RADV

Status:

- Mixed.

What works:

- `VK_EXT_shader_float8` is exposed.
- `VK_KHR_cooperative_matrix` is exposed.
- FP16 cooperative-matrix test passes.
- INT8 cooperative-matrix test passes.

What is missing from the observed capability table:

- FP8 cooperative-matrix operand combinations

Conclusion:

- Vulkan float8 support does not automatically imply usable FP8 cooperative-matrix matmul on this stack.

## Performance notes

The benchmark results matter because they show the lower-level FP8 path is not just a novelty.

Representative results:

- `2048`:
  - fp16: `63.34 TFLOPS`
  - bf16: `62.32 TFLOPS`
  - fp8 `_scaled_mm`: `111.67 TFLOPS`
- `4096`:
  - fp16: `67.05 TFLOPS`
  - bf16: `71.03 TFLOPS`
  - fp8 `_scaled_mm`: `149.52 TFLOPS`

Interpretation:

- The card can benefit materially from FP8 when using the path that actually hits it.
- The missing piece is software integration and exposed public APIs, not proof-of-existence.

## Practical recommendation

Use today:

- fp16 or bf16 for ordinary PyTorch code
- FP8 only when you are willing to use lower-level or experimental paths such as `_scaled_mm`

Do not assume today:

- that generic PyTorch FP8 matmul is ready on ROCm for `gfx1201`
- that Transformer Engine FP8 is usable on this Radeon
- that Vulkan FP8 cooperative-matrix support is present just because `shader_float8` is exposed
