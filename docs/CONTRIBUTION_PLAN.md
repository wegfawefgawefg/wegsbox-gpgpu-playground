# FP8 Contribution Plan

This document turns the current RX 9070 XT findings into concrete upstream work instead of vague "FP8 seems rough" complaints.

## Current observed state

- ROCm 7.2 and PyTorch ROCm run correctly on the RX 9070 XT (`gfx1201`).
- PyTorch exposes FP8 dtypes on GPU and `torch._scaled_mm(...)` works.
- Plain FP8 `a @ b` currently fails with `NotImplementedError: "addmm_cuda" not implemented for 'Float8_e4m3fn'`.
- Vulkan via Mesa RADV exposes `VK_EXT_shader_float8`, but Vulkan cooperative-matrix properties only exposed FP16 and INT8 matrix operand combinations in local tests.
- Transformer Engine ROCm common wheels install, and the PyTorch frontend can be built locally when ROCm include paths are exported.
- Transformer Engine FP8 execution on this machine currently fails with `AssertionError: Device arch gfx94x or gfx95x required for FP8 execution.`

## Priority upstream targets

### 1. PyTorch ROCm: make FP8 matmul usable from normal PyTorch APIs

Problem:
- The interesting low-level primitive exists (`torch._scaled_mm`), but the ordinary path users expect (`torch.matmul`, `mm`, `addmm`, and higher-level layers) is still missing or not dispatched on this stack.

Likely upstream:
- `pytorch/pytorch`

Useful contribution goals:
- Add or enable ROCm FP8 dispatch for `mm`, `addmm`, `bmm`, and `linear`-style paths when the backend can satisfy the operation.
- Reuse the same backend path that powers `_scaled_mm` where appropriate instead of forcing users into a private API.
- Improve the failure mode so users get an actionable message, for example that only `_scaled_mm` is available on ROCm for now.
- Add Radeon RDNA4 coverage in CI or targeted tests where feasible.

Minimal repro to upstream:
- Create two FP8 tensors on ROCm.
- Show that `a @ b` fails while `_scaled_mm(a, col_major(b), ...)` succeeds on the same device.

### 2. ROCm math libraries: verify and tune FP8 GEMM on `gfx1201`

Problem:
- The local smoke test shows FP8 working through one path, but it is not yet obviously the fastest or most ergonomic path.

Likely upstream:
- `ROCm/hipBLASLt`
- possibly `ROCm/rocBLAS` depending on backend ownership

Useful contribution goals:
- Verify which FP8 GEMM modes are intended to be supported on RDNA4/Radeon.
- Benchmark algorithm selection on `gfx1201` across realistic sizes, layouts, and output dtypes.
- Improve docs and examples for FP8 usage on Radeon, not just Instinct.
- Expose better knobs or heuristics for layout-sensitive paths if column-major requirements are still expected.

Immediate local follow-up:
- Expand the current benchmark scripts to cover larger shapes and write structured CSV output.

### 3. ROCm Transformer Engine: clarify Radeon support or add it

Problem:
- The ROCm Transformer Engine source documentation currently focuses on `gfx942,gfx950`, which suggests an MI300/MI350-centered path.
- On this RX 9070 XT (`gfx1201`), the frontend can be built, but runtime FP8 execution asserts that only `gfx94x` or `gfx95x` is supported.

Likely upstream:
- `ROCm/TransformerEngine`

Useful contribution goals:
- Determine whether `gfx1201` is intended to be supported, experimental, or explicitly unsupported.
- If supported: add build/test/documentation coverage for Radeon RDNA4.
- If unsupported: fail early with an explicit message instead of leaving users to discover it through build or runtime breakage.
- Fix frontend build/documentation friction such as ROCm include-path assumptions and wheel/frontend packaging clarity.

Minimal repro to upstream:
- Record the exact install commands attempted, the missing shared object behavior without the frontend package, and any compiler or runtime failures on `gfx1201`.

### 4. Mesa RADV / Vulkan: investigate FP8 cooperative-matrix exposure

Problem:
- The device advertises `VK_EXT_shader_float8`, but the local cooperative-matrix property table did not advertise FP8 matrix operand combinations.

Likely upstream:
- `mesa/mesa`
- Khronos Vulkan conformance and samples, if the gap is spec/test visibility rather than driver support

Useful contribution goals:
- Confirm whether the hardware is expected to expose FP8 through `VK_KHR_cooperative_matrix`.
- If yes, add or debug RADV support for the missing combinations on `gfx1201`.
- If no, document the distinction clearly so developers do not assume `shader_float8` implies FP8 cooperative matmul.
- Upstream a small capability probe or sample so this is easier to validate on future hardware.

Minimal repro to upstream:
- Use the local Vulkan cooperative-matrix query program and attach the property table output from the RX 9070 XT.

### 5. Documentation and sample quality

Problem:
- The current ecosystem makes it too easy to confuse kernel support, library support, and framework integration.

Likely upstream:
- PyTorch docs
- ROCm docs
- Mesa docs or sample repos
- community benchmark repos

Useful contribution goals:
- Publish small, reproducible probes for:
  - PyTorch FP8 dtype availability
  - `_scaled_mm` success
  - plain FP8 matmul failure
  - Vulkan cooperative-matrix capability tables
- Document the exact known-good software stack for Radeon RDNA4 on Ubuntu 24.04.

## What to do first

1. Keep the local repro scripts small and deterministic.
2. Run larger FP16/BF16/FP8 benchmarks and keep the CSV output.
3. Open upstream issues with exact environment data, repro commands, and observed output.
4. Contribute patches only after the owning project confirms expected behavior for `gfx1201`.

## Good issue titles

- `PyTorch ROCm: FP8 matmul/addmm missing on gfx1201 while torch._scaled_mm works`
- `ROCm TransformerEngine: document or add gfx1201/RX 9070 XT support`
- `RADV Vulkan: VK_EXT_shader_float8 exposed but no FP8 cooperative-matrix operand combos on RX 9070 XT`
- `hipBLASLt: benchmark and tune FP8 GEMM on Radeon RX 9070 XT (gfx1201)`
