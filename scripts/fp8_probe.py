#!/usr/bin/env python3

import torch


DTYPE_NAMES = [
    "float8_e4m3fn",
    "float8_e4m3fnuz",
    "float8_e5m2",
    "float8_e5m2fnuz",
]


def col_major_view(t: torch.Tensor) -> torch.Tensor:
    return t.t().contiguous().t()


def main() -> int:
    print(f"torch {torch.__version__}")
    print(f"hip {torch.version.hip}")

    if not torch.cuda.is_available():
        print("cuda_is_available False")
        return 2

    device = torch.device("cuda:0")
    print("cuda_is_available True")
    print(f"device_count {torch.cuda.device_count()}")
    print(f"device0 {torch.cuda.get_device_name(0)}")

    for name in DTYPE_NAMES:
        dtype = getattr(torch, name, None)
        print(f"dtype {name}: {'present' if dtype is not None else 'missing'}")
        if dtype is None:
            continue

        try:
            x = torch.randn((16, 16), device=device, dtype=torch.float16)
            y = x.to(dtype)
            z = y.float()
            print(f"  gpu_tensor {y.dtype} {y.device} sample={float(z[0, 0].item()):.4f}")
        except Exception as exc:
            print(f"  gpu_tensor_failed {type(exc).__name__}: {exc}")

    if not hasattr(torch, "_scaled_mm"):
        print("scaled_mm missing")
        return 0

    print("scaled_mm present")
    try:
        a = torch.ones((128, 128), device=device, dtype=torch.float16).to(torch.float8_e4m3fn)
        b = torch.ones((128, 128), device=device, dtype=torch.float16).to(torch.float8_e4m3fn)
        try:
            out = a @ b
            print(
                "plain_fp8_matmul",
                f"ok dtype={out.dtype} shape={tuple(out.shape)} sample={float(out[0, 0].float().item()):.1f}",
            )
        except Exception as exc:
            print(f"plain_fp8_matmul_failed {type(exc).__name__}: {exc}")

        scale_a = torch.tensor([1.0], device=device, dtype=torch.float32)
        scale_b = torch.tensor([1.0], device=device, dtype=torch.float32)
        out = torch._scaled_mm(a.contiguous(), col_major_view(b), scale_a, scale_b)
        if isinstance(out, tuple):
            out = out[0]
        print(
            "scaled_fp8_matmul",
            f"ok dtype={out.dtype} shape={tuple(out.shape)} sample={float(out[0, 0].float().item()):.1f}",
        )
    except Exception as exc:
        print(f"scaled_fp8_matmul_failed {type(exc).__name__}: {exc}")
        return 1

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
