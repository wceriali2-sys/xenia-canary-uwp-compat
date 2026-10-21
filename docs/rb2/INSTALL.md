# Install or update on Xbox

## Download

Use the assets attached to [release rb2-v1.1.7.4](https://github.com/mateusmol-bruh/xenia-canary-uwp-rb2/releases/tag/rb2-v1.1.7.4). The community ZIP contains:

| File | Purpose |
| --- | --- |
| `xenia-canary-uwp_1.1.7.4_x64.appxbundle` | Signed experimental emulator |
| `XeniaUWPTrace.cer` | Public signing certificate, not a private key |
| `Dependencies/Microsoft.VCLibs.x64.14.00.appx` | Microsoft runtime dependency |
| `profiles/manual-depth/xenia-canary.config.toml` | C: particles with manual depth comparison |
| `profiles/bypass-fallback/xenia-canary.config.toml` | B fallback: particles without depth occlusion |
| `SHA256SUMS.txt` and `release-manifest.json` | Integrity and provenance |

The separate `Source code` downloads supplied by GitHub are for development. They do not include submodule contents; use a Git clone and the preparation script to obtain pinned dependencies.

## Deploy

An Xbox already configured for UWP development is required. Refer to Microsoft's [Xbox Device Portal documentation](https://learn.microsoft.com/en-us/previous-versions/windows/uwp/xbox-apps/device-portal-xbox) for remote-access setup.

1. Close Xenia GPU Trace on the console.
2. Open the console's Device Portal and use its application deployment controls to upload the `.appxbundle`.
3. Provide the included x64 VCLibs dependency if the portal requests it. The package requires `Microsoft.VCLibs.140.00` version `14.0.33519.0` or later.
4. Open **Xenia GPU Trace**, not the original Xenia application. The package identity is `XeniaUWP.GPUTrace`, publisher `CN=XeniaUWPTrace`.

Existing versions 1.1.7.2/1.1.7.3 of this diagnostic package use the same identity and signing certificate. Update them in place; uninstalling is unnecessary and can remove their application data. This package's LocalState is separate from the original Xenia package.

The bundle is self-signed for development deployment. Its public certificate thumbprint is `E6AF9E93AC4A3A6B74C6073007F8E49EFA853E81`; it expires on 2027-10-19. No private signing key is distributed. This release does not require changing Windows-wide certificate trust on the development PC.

## Enable C

1. Close the application after its first launch.
2. Back up `LocalState/xenia-canary.config.toml` for `XeniaUWP.GPUTrace`. The exact storage root is printed near the beginning of its `xenia.log`.
3. Merge the settings below into existing TOML sections, or copy the provided full C profile over the configuration after backing up personal preferences.
4. Reopen the application and start the game.

```toml
[D3D12]
rb2_particle_manual_depth = true
rb2_particle_depth_bypass = false

[GPU]
draw_resolution_scale_x = 1
draw_resolution_scale_y = 1
```

Keep the rendering scale at 1×1. A launch-time `GPU trace: v4 ...` message identifies the experiment's code; the following message confirms that the matching particle draw actually used it:

```text
RB2 experiment v4: manual particle depth applied (tf1 17D70000, 1280x720)
```

This is a once-per-process activation message, not a count of all corrected frames. It proves activation; visual correctness must be judged in gameplay.

## Roll back or disable

Close the application before changing profiles.

- To return to B, set `rb2_particle_manual_depth = false` and `rb2_particle_depth_bypass = true`. No reinstall is needed. B allows particles through geometry.
- To disable both experiments, set both options to `false`.
- The stock Canary executable does not acquire this implementation from the configuration file.

## Optional GPU capture

For a report requiring an XTR, set `[General] controller_hotkeys = true`, restart, then hold **View/Back + LB** for about half a second and release. The diagnostic listener waits **three seconds** before requesting a frame. Reproduce the effect during that delay.

Relative trace paths are resolved under the application's storage root. Find the actual output path in the trace log. Disable the hotkey again for normal play; the supplied profiles have it off.

Only share traces when needed for debugging. The public release deliberately contains the analysis results and screenshots instead of the raw GPU memory captures.
