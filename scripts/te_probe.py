#!/usr/bin/env python3

from importlib.metadata import PackageNotFoundError, version

import torch


def package_version(name: str) -> str:
    try:
        return version(name)
    except PackageNotFoundError:
        return "missing"


def main() -> int:
    print(f"torch {torch.__version__}")
    print(f"hip {torch.version.hip}")
    print(f"pkg transformer_engine {package_version('transformer_engine')}")
    print(f"pkg transformer_engine_rocm {package_version('transformer_engine_rocm')}")
    print(f"pkg transformer_engine_torch {package_version('transformer_engine_torch')}")

    if not torch.cuda.is_available():
        print("cuda_is_available False")
        return 2

    print("cuda_is_available True")
    print(f"device0 {torch.cuda.get_device_name(0)}")

    try:
        import transformer_engine  # noqa: F401
        print("import transformer_engine ok")
    except Exception as exc:
        print(f"import_transformer_engine_failed {type(exc).__name__}: {exc}")
        return 1

    try:
        import transformer_engine.pytorch as te
        from transformer_engine.common import recipe
    except Exception as exc:
        print(f"import_transformer_engine_pytorch_failed {type(exc).__name__}: {exc}")
        return 1

    print(f"te_module {te.__file__}")

    try:
        model = te.Linear(128, 128, bias=True).cuda()
        inp = torch.randn((32, 128), device="cuda", dtype=torch.bfloat16)
        fp8_recipe = recipe.DelayedScaling(margin=0, fp8_format=recipe.Format.E4M3)
        with te.fp8_autocast(enabled=True, fp8_recipe=fp8_recipe):
            out = model(inp)
        loss = out.float().sum()
        loss.backward()
        print(
            "te_linear_fp8 ok",
            f"dtype={out.dtype}",
            f"shape={tuple(out.shape)}",
            f"sample={float(out[0, 0].float().item()):.4f}",
        )
    except Exception as exc:
        print(f"te_linear_fp8_failed {type(exc).__name__}: {exc}")
        return 1

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
