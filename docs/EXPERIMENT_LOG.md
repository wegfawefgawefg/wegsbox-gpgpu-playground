# Experiment Log

This log records the major steps taken so far, what was tried, and what the outcome was.

## 1. Initial state: Ubuntu 24.04 stock kernel did not bring up the card

Observed earlier:

- The RX 9070 XT was detected on PCI.
- The open AMD stack was installed.
- The discrete GPU failed `amdgpu` initialization under the stock Ubuntu 24.04 kernel.

Working conclusion:

- This was not a "missing driver package" problem.
- It was a hardware-enablement problem: kernel plus firmware were too old for the card on the original stack.

## 2. HWE kernel upgrade fixed discrete GPU initialization

Action:

- Installed Ubuntu 24.04 HWE kernel.
- Rebooted into `6.17.0-14-generic`.

Outcome:

- The RX 9070 XT bound successfully to `amdgpu`.
- The card became the active boot VGA device.
- Vulkan and ROCm could then see the discrete GPU.

## 3. Vulkan / RADV validation

Actions:

- Verified `vulkaninfo --summary`.
- Ran `vkmark`.
- Built and ran the local Vulkan cooperative-matrix query tool and test programs.

Outcomes:

- Vulkan works on the RX 9070 XT through RADV.
- The device reports:
  - `VK_KHR_cooperative_matrix`
  - `VK_EXT_shader_float8`
- The local cooperative-matrix property table exposed:
  - FP16 cooperative matrix paths
  - INT8 cooperative matrix paths
- The property table did not expose FP8 cooperative-matrix operand combinations.
- Local fp16 and int8 Vulkan cooperative-matrix tests both succeeded.

## 4. ROCm validation

Actions:

- Installed ROCm 7.2 from AMD’s repository.
- Verified `rocminfo` and `hipconfig`.
- Added the user to `render` and `video`.

Outcome:

- ROCm enumerates the RX 9070 XT as `gfx1201`.
- HIP samples work.
- The basic ROCm path is healthy.

## 5. iGPU disable for clean ROCm state

Reason:

- ROCm documentation warns that AMD integrated graphics should be disabled in BIOS because ROCm can crash when it enumerates the iGPU.

Action:

- Disabled the iGPU in BIOS.

Outcome:

- ROCm now enumerates only the RX 9070 XT and CPU.
- Vulkan now sees only the RX 9070 XT plus CPU fallback.

## 6. PyTorch ROCm validation

Actions:

- Created a local venv under `envs/torch-rocm72`.
- Installed AMD ROCm PyTorch wheels.
- Ran GPU matmul tests.

Outcome:

- `torch.cuda.is_available()` is true on the RX 9070 XT.
- Normal fp16 and bf16 matmul work.
- FP8 dtypes are exposed by PyTorch ROCm.

## 7. FP8 probing in PyTorch

Command:

```bash
/home/vega/Coding/GPGPU/envs/torch-rocm72/bin/python /home/vega/Coding/GPGPU/scripts/fp8_probe.py
```

Observed output:

```text
torch 2.10.0+rocm7.2.0.gitb6ee5fde
hip 7.2.26015
cuda_is_available True
device_count 1
device0 AMD Radeon RX 9070 XT
dtype float8_e4m3fn: present
  gpu_tensor torch.float8_e4m3fn cuda:0 sample=-0.7500
dtype float8_e4m3fnuz: present
  gpu_tensor torch.float8_e4m3fnuz cuda:0 sample=-1.2500
dtype float8_e5m2: present
  gpu_tensor torch.float8_e5m2 cuda:0 sample=1.0000
dtype float8_e5m2fnuz: present
  gpu_tensor torch.float8_e5m2fnuz cuda:0 sample=1.2500
scaled_mm present
plain_fp8_matmul_failed NotImplementedError: "addmm_cuda" not implemented for 'Float8_e4m3fn'
scaled_fp8_matmul ok dtype=torch.float8_e4m3fn shape=(128, 128) sample=128.0
```

Outcome:

- FP8 types exist and GPU tensors work.
- Plain FP8 matmul still fails.
- Lower-level `_scaled_mm` succeeds.

## 8. FP8 benchmarking

Benchmark command example:

```bash
/home/vega/Coding/GPGPU/envs/torch-rocm72/bin/python /home/vega/Coding/GPGPU/scripts/matmul_bench.py --sizes 1024,2048 --warmup 2 --iters 5 --csv /home/vega/Coding/GPGPU/results/matmul.csv
```

Saved CSV:

- `/home/vega/Coding/GPGPU/results/matmul.csv`

Important result:

- Small cases were misleading.
- At larger sizes, FP8 `_scaled_mm` is clearly faster than fp16/bf16 on this card.

Representative results:

- `1024`:
  - fp16: `28.39 TFLOPS`
  - bf16: `29.00 TFLOPS`
  - fp8 `_scaled_mm`: `23.64 TFLOPS`
- `2048`:
  - fp16: `63.34 TFLOPS`
  - bf16: `62.32 TFLOPS`
  - fp8 `_scaled_mm`: `111.67 TFLOPS`
- `4096`:
  - fp16: `67.05 TFLOPS`
  - bf16: `71.03 TFLOPS`
  - fp8 `_scaled_mm`: `149.52 TFLOPS`

Interpretation:

- The earlier "FP8 is slower" impression came from an overhead-dominated small benchmark.
- The lower-level FP8 path is real and fast enough to matter on the RX 9070 XT.

## 9. Transformer Engine ROCm exploration

Initial state:

- `transformer_engine` and `transformer_engine_rocm` installed.
- `import transformer_engine.pytorch` initially failed because the torch frontend shared library was missing.

Action:

- Installed `transformer_engine_torch`.
- The build required exported ROCm include paths:

```bash
env CPLUS_INCLUDE_PATH=/opt/rocm/include CPATH=/opt/rocm/include ROCM_PATH=/opt/rocm HIP_PATH=/opt/rocm ...
```

Outcome:

- The PyTorch frontend now imports.
- FP8 execution still fails on this card.

Command:

```bash
env CPLUS_INCLUDE_PATH=/opt/rocm/include CPATH=/opt/rocm/include ROCM_PATH=/opt/rocm HIP_PATH=/opt/rocm /home/vega/Coding/GPGPU/envs/torch-rocm72/bin/python /home/vega/Coding/GPGPU/scripts/te_probe.py
```

Observed output:

```text
torch 2.10.0+rocm7.2.0.gitb6ee5fde
hip 7.2.26015
pkg transformer_engine 2.4.0
pkg transformer_engine_rocm 2.4.0
pkg transformer_engine_torch 2.4.0
cuda_is_available True
device0 AMD Radeon RX 9070 XT
import transformer_engine ok
te_module /home/vega/Coding/GPGPU/envs/torch-rocm72/lib/python3.12/site-packages/transformer_engine/pytorch/__init__.py
te_linear_fp8_failed AssertionError: Device arch gfx94x or gfx95x required for FP8 execution.
```

Interpretation:

- The failure is not just packaging.
- Transformer Engine FP8 is currently runtime-gated away from `gfx1201`.
