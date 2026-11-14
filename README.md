**Xenia UWP 1.1.7.11** restores missing effects in the reported Battle of Z Xbox Series X test. See [Release uwp-v1.1.7.11](https://github.com/mateusmol-bruh/xenia-canary-uwp-rb2/releases/tag/uwp-v1.1.7.11) and [installation notes](docs/v11/README.md).

<p align="center">
  <img src="docs/rb2/images/banner.svg" alt="Xenia UWP community fork — Raging Blast 2 Ki effects" width="100%">
</p>

<p align="center">
  <strong>Experimental Ki particle visibility and depth occlusion for Xbox Series X.</strong><br>
  <a href="https://github.com/mateusmol-bruh/xenia-canary-uwp-rb2/releases/tag/rb2-v1.1.7.4">Download v1.1.7.4</a> ·
  <a href="docs/rb2/INSTALL.md">Installation</a> ·
  <a href="docs/rb2/BUILDING.md">Build from source</a> ·
  <a href="README.pt-BR.md">Português</a>
</p>

## What this fork does

This community fork of [danprice142/xenia-canary-uwp](https://github.com/danprice142/xenia-canary-uwp) adds a targeted workaround for missing Ki effects in **Dragon Ball: Raging Blast 2**. An initial depth bypass restored the particles but allowed them to appear through characters and scenery. The current **profile C** compares particle depth against the main scene depth texture to recover occlusion.

**Profile C was activated on an Xbox Series X, and the tester reported that the occlusion problem appeared corrected.** This is a focused experimental workaround, with limited gameplay coverage. It is not an official Xenia release or a `.patch.toml` game-memory patch.

| Item | Validated configuration |
| --- | --- |
| Application | **Xenia GPU Trace 1.1.7.4**, UWP x64 |
| Console | Xbox Series X, Developer Mode |
| Game Title ID | `4E4D0826` |
| Executable module hash | `6FA562FD88CA8A6B` |
| Internal rendering scale | **1×1** |
| Fix | `rb2_particle_manual_depth = true` |
| Plain depth bypass | `rb2_particle_depth_bypass = false` |

## Evidence and screenshots

These real images were extracted from the tester's GPU captures. They document the **earlier A/B investigation**, at different captured instants. They are **not screenshots of profile C**.

<table>
  <tr>
    <th>A — original depth path</th>
    <th>B — depth bypass, diagnostic only</th>
  </tr>
  <tr>
    <td><img src="docs/rb2/images/baseline-no-aura.png" alt="Profile A capture: charging pose without the volumetric aura" width="640"></td>
    <td><img src="docs/rb2/images/bypass-restored-aura.png" alt="Profile B capture: bright restored aura, before manual depth occlusion" width="640"></td>
  </tr>
  <tr>
    <td>The volumetric aura is missing.</td>
    <td>The aura returns, but depth occlusion is bypassed.</td>
  </tr>
</table>

For C, the subsequent Xbox log records:

```text
RB2 experiment v4: manual particle depth applied (tf1 17D70000, 1280x720)
```

The tester then reported apparent occlusion correction. No C screenshot has been supplied yet. See [validation and limitations](docs/rb2/VALIDATION.md) for the distinction between log evidence, local shader checks and visual feedback.

## Install and enable

1. Download **`RB2-UWP-1.1.7.4-community.zip`** from [Releases](https://github.com/mateusmol-bruh/xenia-canary-uwp-rb2/releases/tag/rb2-v1.1.7.4).
2. Close Xenia GPU Trace. Install or update the included `.appxbundle` using Xbox Device Portal. The ZIP contains the public certificate and VCLibs dependency if required.
3. Back up the application's current configuration. With the application closed, merge the following settings into **Xenia GPU Trace's** `LocalState/xenia-canary.config.toml`:

```toml
[D3D12]
rb2_particle_manual_depth = true
rb2_particle_depth_bypass = false

[GPU]
draw_resolution_scale_x = 1
draw_resolution_scale_y = 1
```

**Edit existing sections instead of adding duplicate TOML sections.** Full profiles are in [`configs/rb2`](configs/rb2); back up personal settings before replacing the entire configuration.

The application keeps the identity `XeniaUWP.GPUTrace`, separate from the original Xenia package. Existing diagnostic installations can be updated without uninstalling. See the [installation and rollback guide](docs/rb2/INSTALL.md).

## Compatibility and scope

- **The TOML alone does not implement the fix in stock Xenia Canary.** The required native shader translation and draw-state changes are in this fork.
- The current experiment targets one identified particle shader and its observed half-resolution render pass. Other passes may be unaffected.
- Windows desktop builds, Vulkan, other Xbox models, different executables and higher internal rendering scales have not been validated for this fix.
- The aura surrounds a character, so particles in front of the body may correctly remain visible. Bloom can also leave a halo near edges.
- The captured snapshots did not isolate an active Kamehameha beam. Beam-specific coverage still needs a well-timed visual report.

## Development

The complete emulator sources and pinned submodule references are retained. The published binary was built from upstream commit `f9ed10f332e7d56c2f3bd16e591b93164428366e` plus the functional changes in this branch. Community documentation and portable build preparation were added afterward; the release manifest records source-file hashes and binary provenance.

```powershell
git clone --branch rb2-ki-occlusion https://github.com/mateusmol-bruh/xenia-canary-uwp-rb2.git
cd xenia-canary-uwp-rb2
python tools/rb2/prepare_uwp.py
python tools/rb2/build_uwp.py
```

Windows, Visual Studio with C++/UWP tools, Windows SDK **10.0.22621.0**, Python, Git and CMake/Ninja are required. The preparation script restores pinned dependencies, generates the UWP solution and applies the documented build compatibility adjustments. Builds are **unsigned by default**; developers provide their own signing certificate.

Read [BUILDING.md](docs/rb2/BUILDING.md) before compiling and [TECHNICAL.md](docs/rb2/TECHNICAL.md) before changing the workaround. The source is prepared for development; a full clean rebuild using the new community wrapper has not yet been performed. The downloadable binary is the already tested build.

## Report results

Open an [issue](https://github.com/mateusmol-bruh/xenia-canary-uwp-rb2/issues) with your console, application version, executable hash, render scale, character/stage/attack and a screenshot or short video. Include the activation line from `xenia.log`; redact account and filesystem details before attaching a full log.

If C regresses, close the application and use [`bypass-fallback.toml`](configs/rb2/bypass-fallback.toml). That restores the earlier B behavior, including its known through-geometry limitation. Both options can be set to `false` to disable the workaround.

## Credits and license

- [Xenia Project](https://github.com/xenia-project/xenia) and [Xenia Canary](https://github.com/xenia-canary/xenia-canary): emulator and graphics translation infrastructure.
- [danprice142/xenia-canary-uwp](https://github.com/danprice142/xenia-canary-uwp): UWP fork and Blades UI base.
- **mateusmol-bruh**: Xbox Series X testing, GPU captures, feedback and community publication; the targeted modifications were developed with Codex assistance.

The emulator retains its [BSD 3-Clause license](LICENSE). Dependencies retain their respective licenses. The game screenshots illustrate compatibility testing; game artwork belongs to its respective rights holders and is not licensed as emulator source code. See [third-party notices](docs/rb2/THIRD-PARTY.md) and the preserved [upstream README](docs/upstream/README.md).

This fork is not affiliated with or endorsed by Microsoft, the Xenia maintainers or the game's rights holders. No game executable, game archive or GPU trace is distributed here.
