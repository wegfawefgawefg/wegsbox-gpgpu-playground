#!/usr/bin/env python3

import argparse
import csv
import statistics
import time
from pathlib import Path

import torch


def col_major_view(t: torch.Tensor) -> torch.Tensor:
    return t.t().contiguous().t()


def timed(fn, warmup: int, iters: int):
    for _ in range(warmup):
        fn()
    torch.cuda.synchronize()

    samples = []
    for _ in range(iters):
        t0 = time.perf_counter()
        out = fn()
        torch.cuda.synchronize()
        samples.append((time.perf_counter() - t0) * 1000.0)
    return out, samples


def tflops_for_square_gemm(size: int, mean_ms: float) -> float:
    seconds = mean_ms / 1000.0
    if seconds <= 0.0:
        return 0.0
    ops = 2.0 * float(size) * float(size) * float(size)
    return ops / seconds / 1.0e12


def summarize(name: str, out: torch.Tensor, samples: list[float], size: int) -> dict[str, object]:
    mean_ms = statistics.mean(samples)
    return {
        "name": name,
        "dtype": str(out.dtype),
        "mean_ms": mean_ms,
        "median_ms": statistics.median(samples),
        "min_ms": min(samples),
        "tflops": tflops_for_square_gemm(size, mean_ms),
        "sample": float(out[0, 0].float().item()),
    }


def bench_fp16(size: int, warmup: int, iters: int, device: torch.device):
    a = torch.randn((size, size), device=device, dtype=torch.float16)
    b = torch.randn((size, size), device=device, dtype=torch.float16)
    out, samples = timed(lambda: a @ b, warmup, iters)
    return summarize("fp16_matmul", out, samples, size)


def bench_bf16(size: int, warmup: int, iters: int, device: torch.device):
    a = torch.randn((size, size), device=device, dtype=torch.bfloat16)
    b = torch.randn((size, size), device=device, dtype=torch.bfloat16)
    out, samples = timed(lambda: a @ b, warmup, iters)
    return summarize("bf16_matmul", out, samples, size)


def bench_fp8_scaled(size: int, warmup: int, iters: int, device: torch.device):
    a = torch.randn((size, size), device=device, dtype=torch.float16).to(torch.float8_e4m3fn)
    b = torch.randn((size, size), device=device, dtype=torch.float16).to(torch.float8_e4m3fn)
    b = col_major_view(b)
    scale_a = torch.tensor([1.0], device=device, dtype=torch.float32)
    scale_b = torch.tensor([1.0], device=device, dtype=torch.float32)

    def run():
        out = torch._scaled_mm(a, b, scale_a, scale_b)
        return out[0] if isinstance(out, tuple) else out

    out, samples = timed(run, warmup, iters)
    return summarize("fp8_scaled_mm_e4m3fn", out, samples, size)


def parse_sizes(value: str) -> list[int]:
    sizes = []
    for part in value.split(","):
        item = part.strip()
        if not item:
            continue
        sizes.append(int(item))
    if not sizes:
        raise argparse.ArgumentTypeError("at least one matrix size is required")
    return sizes


def write_csv(rows: list[dict[str, object]], path: Path) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", newline="", encoding="ascii") as handle:
        writer = csv.DictWriter(
            handle,
            fieldnames=["size", "name", "dtype", "mean_ms", "median_ms", "min_ms", "tflops", "sample"],
        )
        writer.writeheader()
        writer.writerows(rows)


def main() -> int:
    parser = argparse.ArgumentParser(description="Simple ROCm matmul benchmark on the active CUDA/HIP device.")
    parser.add_argument("--size", type=int, default=None, help="Single square matrix dimension")
    parser.add_argument(
        "--sizes",
        type=parse_sizes,
        default=None,
        help="Comma-separated square matrix dimensions, for example 1024,2048,4096",
    )
    parser.add_argument("--warmup", type=int, default=3, help="Warmup iterations per kernel")
    parser.add_argument("--iters", type=int, default=10, help="Measured iterations per kernel")
    parser.add_argument("--csv", type=Path, default=None, help="Optional CSV output path")
    args = parser.parse_args()

    if not torch.cuda.is_available():
        print("cuda_is_available False")
        return 2

    sizes = args.sizes
    if sizes is None:
        sizes = [args.size or 2048]

    device = torch.device("cuda:0")
    print(f"torch {torch.__version__}")
    print(f"hip {torch.version.hip}")
    print(f"device0 {torch.cuda.get_device_name(0)}")
    print("sizes", ",".join(str(size) for size in sizes))

    benches = [bench_fp16, bench_bf16]
    if hasattr(torch, "_scaled_mm") and hasattr(torch, "float8_e4m3fn"):
        benches.append(bench_fp8_scaled)

    csv_rows: list[dict[str, object]] = []
    for size in sizes:
        print(f"size {size}")
        for bench in benches:
            try:
                result = bench(size, args.warmup, args.iters, device)
                print(
                    result["name"],
                    f"dtype={result['dtype']}",
                    f"mean_ms={result['mean_ms']:.3f}",
                    f"median_ms={result['median_ms']:.3f}",
                    f"min_ms={result['min_ms']:.3f}",
                    f"tflops={result['tflops']:.3f}",
                    f"sample={result['sample']:.4f}",
                )
                csv_rows.append({"size": size, **result})
            except Exception as exc:
                print(f"{bench.__name__}_failed size={size} {type(exc).__name__}: {exc}")

    if args.csv is not None:
        write_csv(csv_rows, args.csv)
        print(f"csv {args.csv}")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
