# Draft Issue: RADV exposes `VK_EXT_shader_float8` but not FP8 cooperative-matrix operand combos on gfx1201

## Suggested title

`RADV/gfx1201: VK_EXT_shader_float8 exposed but VK_KHR_cooperative_matrix properties do not advertise FP8 operand combinations`

## Suggested repo

- `mesa/mesa`

## Draft body

### Summary

On an AMD Radeon RX 9070 XT (`gfx1201`) running RADV, Vulkan reports both:

- `VK_EXT_shader_float8`
- `VK_KHR_cooperative_matrix`

However, querying cooperative-matrix properties does not show FP8 operand combinations. The local property table shows FP16 and INT8 combinations but nothing for float8.

I am filing this mainly to determine whether this is expected on `gfx1201` or whether RADV is missing FP8 cooperative-matrix exposure for this hardware.

### Environment

- OS: Ubuntu 24.04.4 LTS
- Kernel: `6.17.0-14-generic`
- GPU: AMD Radeon RX 9070 XT
- Vulkan device: `AMD Radeon RX 9070 XT (RADV GFX1201)`
- Vulkan API version: `1.4.318`
- Mesa: `25.2.8-0ubuntu0.24.04.1`

### Repro approach

I used a local Vulkan capability probe that:

1. selects the discrete AMD GPU
2. checks device extensions
3. calls `vkGetPhysicalDeviceCooperativeMatrixPropertiesKHR`
4. prints the returned matrix property table

### Observed output

```text
device: AMD Radeon RX 9070 XT (RADV GFX1201)
api_version: 1.4.318
has_vk_khr_cooperative_matrix: true
has_vk_ext_shader_float8: true
cooperative_matrix_property_count: 20
[4] M=16 N=16 K=16 A=float16 B=float16 C=float16 R=float16 scope=subgroup sat=false
[5] M=16 N=16 K=16 A=float16 B=float16 C=float32 R=float32 scope=subgroup sat=false
[8] M=16 N=16 K=16 A=uint8 B=uint8 C=uint32 R=uint32 scope=subgroup sat=false
[9] M=16 N=16 K=16 A=uint8 B=uint8 C=sint32 R=sint32 scope=subgroup sat=false
[11] M=16 N=16 K=16 A=uint8 B=sint8 C=uint32 R=uint32 scope=subgroup sat=false
[12] M=16 N=16 K=16 A=uint8 B=sint8 C=sint32 R=sint32 scope=subgroup sat=false
[14] M=16 N=16 K=16 A=sint8 B=uint8 C=uint32 R=uint32 scope=subgroup sat=false
[15] M=16 N=16 K=16 A=sint8 B=uint8 C=sint32 R=sint32 scope=subgroup sat=false
[17] M=16 N=16 K=16 A=sint8 B=sint8 C=uint32 R=uint32 scope=subgroup sat=false
[18] M=16 N=16 K=16 A=sint8 B=sint8 C=sint32 R=sint32 scope=subgroup sat=false
```

### Additional context

On the same machine:

- a local FP16 Vulkan cooperative-matrix test passes
- a local INT8 Vulkan cooperative-matrix test passes

So the question is specifically about FP8 exposure, not cooperative matrix support in general.

### Request

Please clarify:

- whether FP8 cooperative-matrix operand combinations are expected on `gfx1201`
- whether `VK_EXT_shader_float8` without FP8 coopmat exposure is the intended behavior here
- whether this is a missing RADV implementation detail or a hardware/spec limitation
