# Draft Issue: PyTorch ROCm FP8 matmul missing on gfx1201 while `_scaled_mm` works

## Suggested title

`ROCm/gfx1201: float8 matmul/addmm not implemented while torch._scaled_mm works on Radeon RX 9070 XT`

## Suggested repo

- `pytorch/pytorch`

## Draft body

### Summary

On an AMD Radeon RX 9070 XT (`gfx1201`) with ROCm 7.2 and PyTorch ROCm 2.10.0, FP8 dtypes are exposed and `torch._scaled_mm(...)` works on the GPU, but ordinary FP8 `matmul` fails through the `addmm_cuda` path.

This makes FP8 available only through a lower-level/private API even though there is a working backend path on the same machine.

### Environment

- OS: Ubuntu 24.04.4 LTS
- Kernel: `6.17.0-14-generic`
- GPU: AMD Radeon RX 9070 XT
- ROCm agent: `gfx1201`
- ROCm: `7.2`
- PyTorch: `2.10.0+rocm7.2.0.gitb6ee5fde`
- HIP runtime as reported by torch: `7.2.26015`

### Repro

```python
import torch

def col_major_view(t):
    return t.t().contiguous().t()

device = "cuda"
print(torch.__version__)
print(torch.version.hip)
print(torch.cuda.is_available())
print(torch.cuda.get_device_name(0))

a = torch.ones((128, 128), device=device, dtype=torch.float16).to(torch.float8_e4m3fn)
b = torch.ones((128, 128), device=device, dtype=torch.float16).to(torch.float8_e4m3fn)

try:
    out = a @ b
    print("plain matmul ok", out.dtype, out.shape, float(out[0, 0].float()))
except Exception as exc:
    print("plain matmul failed", type(exc).__name__, exc)

scale_a = torch.tensor([1.0], device=device, dtype=torch.float32)
scale_b = torch.tensor([1.0], device=device, dtype=torch.float32)
out = torch._scaled_mm(a.contiguous(), col_major_view(b), scale_a, scale_b)
if isinstance(out, tuple):
    out = out[0]
print("scaled_mm ok", out.dtype, out.shape, float(out[0, 0].float()))
```

### Observed output

```text
plain matmul failed NotImplementedError "addmm_cuda" not implemented for 'Float8_e4m3fn'
scaled_mm ok torch.float8_e4m3fn torch.Size([128, 128]) 128.0
```

### Expected behavior

One of:

- FP8 `matmul/mm/addmm` should dispatch correctly on this ROCm path when the backend can satisfy it, or
- the failure mode should explain that only `_scaled_mm` is supported on ROCm today

### Why this seems like a framework gap

- FP8 dtypes are present.
- FP8 tensors live on the GPU correctly.
- `_scaled_mm` works on the same device.
- The failure is specifically the higher-level `addmm` path not being implemented.

### Additional notes

On the same machine, a small local benchmark shows the FP8 `_scaled_mm` path materially outperforming fp16/bf16 at larger square GEMM sizes, so this is not just a theoretical capability.

Representative local results:

- `2048`:
  - fp16: `63.34 TFLOPS`
  - bf16: `62.32 TFLOPS`
  - fp8 `_scaled_mm`: `111.67 TFLOPS`
- `4096`:
  - fp16: `67.05 TFLOPS`
  - bf16: `71.03 TFLOPS`
  - fp8 `_scaled_mm`: `149.52 TFLOPS`
