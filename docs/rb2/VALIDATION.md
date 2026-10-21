# Validation record

## What was checked

| Evidence | Result | Practical limit |
| --- | --- | --- |
| Five XTR captures from the corrected trace writer | 79 + 64 + 45 + 78 + 46 = **312** matching particle draws retain the observed `tf1` depth descriptor | Descriptor/resource evidence, not proof of Xbox shader sampling correctness by itself |
| Offline DXBC translation and reflection | Manual bindless/bindful, early-depth-hint, binding-only and option-disabled variants passed | Windows toolchain checks |
| Direct3D 12 WARP pipeline creation | Accepted bytecode, binding layouts and vertex/pixel linkage for all five variants | Software D3D12 validation, not an Xbox rendering test |
| MSBuild compilation and UWP packaging | Release x64 bundle generated successfully | Original build environment, not a clean community-wrapper rebuild |
| Bundle integrity | ZIP CRC, APPX block-map hashes, identity, architecture and code markers verified | File integrity |
| Signing | CMS signature mathematically verified against the expected certificate | Self-signed development certificate; this check does not establish a public trust chain |
| Xbox Series X session | Log shows C enabled, B disabled, scale 1×1 and the actual manual-depth activation message | One reported test session |
| User visual feedback | Tester reported that occlusion apparently was corrected | No new C image/XTR or exact reference-console comparison |

Machine-readable records are in [`validation/`](validation). The original package/shader reports retain `xbox_runtime_tested: false` because they were created before deployment. The later [`xbox-user-result.json`](validation/xbox-user-result.json) separately records the Xbox activation and tester feedback; those are distinct evidence sources.

## Known game version

```text
Title ID:    4E4D0826
Module hash: 6FA562FD88CA8A6B
Pixel shader: 2AAFFE32D9B7FC18
```

The Xbox log's SHA256 is recorded without publishing the raw log or its account/filesystem details. The main activation message is emitted once per emulator process.

## Image provenance

| Repository image | Source capture | Description |
| --- | --- | --- |
| `images/baseline-no-aura.png` | `4E4D0826_10762.xtr` | Profile A; Ki charge pose without the volumetric aura |
| `images/bypass-restored-aura.png` | `4E4D0826_20228.xtr` | Profile B; restored bright aura with depth bypass |

They are initial EDRAM snapshots from different instants, not a perfectly matched A/B frame pair. They are not evidence of C's occlusion quality. The repository banner is a separate original vector graphic.

## Remaining coverage

- Other characters, transformations, stages and attacks.
- An active Kamehameha beam isolated in a visual capture.
- Longer-session behavior and performance measurements.
- Other game executables or updates, consoles, rendering scales and backends.
- A clean build through the community preparation wrapper.
- Comparison with original Xbox 360 rendering.

The successful report supports continued use of C for the tested configuration; it does not establish complete game compatibility.
