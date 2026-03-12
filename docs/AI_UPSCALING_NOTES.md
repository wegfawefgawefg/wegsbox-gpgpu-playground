# AI Upscaling Notes

This note answers the practical question: what AMD upscaling technology can realistically be used from this Linux Vulkan setup on the RX 9070 XT?

## What the user means here

The feature being described is the usual "render at lower resolution, then upscale to a higher-resolution output" path used in games and other realtime rendering workloads.

For AMD, this mostly points to:

- FidelityFX Super Resolution (FSR)
- the newer FSR 4 machine-learning-based path for supported RX 9000-series hardware

## Practical answer for this machine

- The RX 9070 XT is the right class of hardware for AMD’s newer ML upscaling path.
- That does not mean there is a clean Linux-wide Vulkan toggle that enables it for arbitrary apps or videos.
- On Linux today, the realistic paths are still:
  - games/applications that already ship FSR integration
  - custom Vulkan applications that integrate the open FidelityFX SDK / Vulkan backend pieces

## What appears possible

### 1. Use built-in game support

If a game already supports FSR, then the game can use its own integration path.

This is the simplest path for actually playing games with upscaling.

### 2. Use FidelityFX components in your own Vulkan software

AMD’s FidelityFX SDK has Vulkan backend support for the open SDK path.

That means:

- a custom Vulkan renderer can integrate FidelityFX techniques
- this is relevant for engine work or graphics experiments
- it is not a system-wide "turn on AI upscaling for everything" feature

### 3. Experiment with video pipelines yourself

In principle, a custom Vulkan compute or media pipeline could do super-resolution-style processing.

But:

- that is a project
- not a built-in turnkey feature exposed by the stack we have today

## What does not look realistic right now

### 1. Official AMD FSR 4 as a general Linux Vulkan feature

The current official FSR 4 / FSR API materials point toward a Windows / DirectX 12 style integration path rather than a generic Linux Vulkan deployment model.

So the answer is not:

- "yes, just install AMD’s upscaler and any Vulkan app can use it"

It is more like:

- "yes, the hardware class is right, but the official productized path is not aimed at Linux-wide Vulkan use right now"

### 2. System-wide AI upscaling for arbitrary desktop apps or videos

There is no current local evidence of a supported AMD-provided Linux feature that globally intercepts desktop output, game frames, or video frames and applies FSR 4 style ML upscaling automatically.

## Good experiments to try later

If this becomes a parallel graphics project, good next steps would be:

1. Track down a Vulkan sample or open-source renderer that already integrates FidelityFX on Linux.
2. Verify which FSR generation it actually uses.
3. Try one or two Proton games with built-in FSR options on the RX 9070 XT.
4. If the goal is video rather than games, evaluate dedicated video super-resolution tools separately from the game upscaling stack.

## Current recommendation

For now:

- treat FSR / upscaling as a graphics-feature project, separate from the ROCm FP8 work
- assume Vulkan graphics and FidelityFX integration are possible
- do not assume official AMD FSR 4 ML upscaling is available as a clean Linux Vulkan runtime feature
