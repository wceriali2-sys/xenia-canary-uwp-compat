# Targeted particle depth workaround

## Observation

The RB2 captures showed a half-resolution particle pass whose intermediate depth region was zero in the captured EDRAM. Disabling its depth test restored the missing aura, establishing a useful diagnostic workaround but also removing occlusion against the body and scenery. The underlying cause of the intermediate depth problem has not been established.

All **312 matching particle draws** in five subsequent captures retained the main scene's depth texture in fetch slot `tf1`. It was D24 (`k_24_8`), 1280×720, at guest address `0x17D70000`. That made a direct scene-depth comparison possible without relying on the intermediate depth buffer.

## Profile C implementation

In `D3D12CommandProcessor::IssueDraw`, manual depth is enabled only when these observed conditions match:

| Guard | Value |
| --- | --- |
| Option | `rb2_particle_manual_depth = true` |
| Title ID | `0x4E4D0826` |
| Render-target backend | Host render targets / RTV |
| Particle pixel shader hash | `0x2AAFFE32D9B7FC18` |
| Surface pitch | 640 |
| Color EDRAM base | 720 |
| Depth EDRAM base | 1800 |
| Guest depth state | Enabled, LessEqual, no depth write and no stencil |
| Actual render scale | 1×1 |
| Fetch slot 1 | Texture, D24, address `0x17D70000`, 1280×720 |

The normalized host depth test is disabled for the matching draw. Guest registers are not overwritten. A new pixel shader modification flag selects a separate shader/pipeline variant.

The DXBC translator then reserves an unsigned 2D texture binding for `tf1`. In the manual-depth variant it loads scene depth at:

```text
texel.xy = floor(SV_Position.xy * 2)
array_layer = 0
mip = 0

discard if SV_Position.z > scene_depth + 0.000002
```

The 2× coordinate conversion maps the observed 640×360 particle pass to the 1280×720 depth texture. An integer `Load` avoids blending unrelated depths across silhouette boundaries. The fixed tolerance accounts for small D24 rounding differences; it has not been calibrated across all gameplay.

The translator supports bindless and bindful texture access. Xenia shares binding metadata between all modifications of a guest shader, so the extra binding is reserved consistently for every translation of this shader hash whenever the option is enabled, including variants retranslated from the persistent pipeline cache. Only draws passing the native guards receive the manual comparison. Change options with the application closed.

## Fallback and limitations

`rb2_particle_depth_bypass` remains a separate option. If both options are true, C takes precedence on matching draws; the bypass can still apply where its common guards match. Supplied profiles select one option at a time.

Profile C does not repair the game's original depth-copy pass. It is an opt-in workaround scoped to observed resources and rendering state. Fixed resource addresses, render scale and shader identity limit coverage. If its guards do not match and bypass is false, that draw keeps its normal behavior.

The effect can legitimately appear in front of the character. Bloom or later compositing may spread brightness past an occlusion boundary. A screenshot alone must distinguish these behaviors from actual through-geometry particles.

This code is not a `.patch.toml` game-memory patch. A stock Canary port requires adapting the native changes and validating that branch's resource bindings, shader modification layout and GPU behavior. Do not assume a text configuration transfers the implementation.

## Additional diagnostic changes retained

- GPU frame trace writing remains available in the Release build.
- View/Back + LB schedules a frame capture after a three-second delay, with a hold-edge latch.
- The controller state request uses the controller driver filter rather than a zero filter.
- Relative trace output paths resolve under emulator storage, with open/write diagnostics.
- GPU memory trace downloads advance their source buffer offset between ranges. Earlier traces without this fix can contain duplicated data for separate download ranges.
- Package identity and protocol are isolated from the original emulator: `XeniaUWP.GPUTrace` and `xeniagputrace`.

These diagnostics are part of the tested binary. The controller capture hotkey and continuous trace stream are disabled in the supplied normal-use profiles. No broad performance claim is made.
