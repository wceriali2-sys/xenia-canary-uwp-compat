# Build the UWP target

## Toolchain

The tested binary used:

| Component | Version |
| --- | --- |
| Source base | `danprice142/xenia-canary-uwp` at `f9ed10f332e7d56c2f3bd16e591b93164428366e` |
| IDE/toolchain | Visual Studio Community 2026, MSVC **14.51.36231 / v145** |
| Windows SDK | **10.0.22621.0** |
| C++/WinRT NuGet | **2.0.250303.1** |
| Target | Release, UWP x64 |
| Package identity | `XeniaUWP.GPUTrace`, version **1.1.7.4** |

Visual Studio 2022 with v143 is supported as a preparation option, but that toolchain was not used to produce this release. Its resulting binary still needs testing.

Install Visual Studio's C++ desktop tools, UWP support with C++ UWP tools, CMake/Ninja and SDK 22621. The component checklist [`tools/rb2/uwp.vsconfig`](../../tools/rb2/uwp.vsconfig) can be imported in Visual Studio Installer. Also install Python 3.10+ and Git. The scripts use `vswhere` to discover the IDE; no administrator action is performed by them.

Allow ample disk space for the compiler, dependency sources, objects and application packaging. A clean emulator build is substantially larger than the downloadable application.

## Clone and prepare

```powershell
git clone --branch rb2-ki-occlusion https://github.com/mateusmol-bruh/xenia-canary-uwp-rb2.git
cd xenia-canary-uwp-rb2
python tools/rb2/prepare_uwp.py
```

Preparation performs these steps:

1. Initializes the pinned root submodules. Nested DXC test dependencies are not required for this UWP target.
2. Applies the small FFmpeg Premake compatibility patch in `tools/rb2/patches`.
3. Downloads C++/WinRT from NuGet's public feed, verifies its pinned SHA512 and generates the selected SDK's projection before native project references compile.
4. Uses CMake/Ninja to generate zlib-ng headers and `gzread.c`, then copies them to the source locations expected by Premake.
5. Generates Visual Studio projects, adds UWP Release/x64 to `build/xenia.sln`, aligns the native and UWP C++/WinRT projections and selects conservative compilation parallelism.
6. Generates `build/version.h` from the current Git commit and records the local toolchain in ignored `build/rb2-toolchain.json`.

Dependencies remain at their parent repository's gitlinks. The FFmpeg compatibility patch and generated zlib files are local preparation outputs, not new unpublished submodule commits. Re-run preparation after updating dependencies; do not reset a modified dependency before saving independent work.

To choose another installation or toolset:

```powershell
python tools/rb2/prepare_uwp.py --vs-path "C:\Program Files\Microsoft Visual Studio\18\Community" --toolset v145 --sdk 10.0.22621.0
```

Use `--skip-submodules` only when the required submodules are already initialized at the pinned commits.

## Compile

```powershell
python tools/rb2/build_uwp.py --validate-only
python tools/rb2/build_uwp.py --jobs 2
```

The wrapper invokes MSBuild with:

```text
build/xenia.sln /t:xenia-canary-uwp
/p:Configuration=Release /p:Platform=Windows
/p:PlatformToolset=<selected toolset>
/p:WindowsTargetPlatformVersion=10.0.22621.0
/p:AppxPackageSigningEnabled=false
/p:GenerateAppxPackageOnBuild=true
```

Unsigned packages appear under `build/AppPackages/xenia-canary-uwp/`. `build/` is generated and ignored; it is intentionally not committed. The app project's intermediate directory is relative to the checkout.

The preparation and solution mapping can be checked without recompiling the full emulator. **A complete clean rebuild through this new wrapper has not been performed.** The release is the original signed 1.1.7.4 binary previously built with MSBuild and tested on Xbox; the wrapper captures its required setup steps. Do not treat its presence as a claim of tested hosted CI or bit-for-bit reproducibility.

## Signing a development build

The published application is signed, but its private key is not included. The source project defaults to unsigned packaging and no longer references the upstream example key/password. Use your own development certificate and `signtool` to sign your locally produced bundle:

```powershell
signtool sign /sha1 YOUR_CERTIFICATE_THUMBPRINT /fd SHA256 path\to\your.appxbundle
```

The certificate subject must match your package's manifest publisher. Use a distinct package identity when distributing your own independently signed build, and provide its public certificate as appropriate. Never commit the private key or its password.

## Release provenance

The downloadable build predates this community repository's documentation/tooling commit. The functional source files copied from the tested working tree are recorded by SHA256 in the release manifest; publishing the repository did not rebuild or re-sign the tested bundle. Generated build metadata retains the original diagnostic branch label and base hash in that binary.

This difference is intentional and documented. Future builds should use their actual repository commit in `build/version.h` and receive a new package version.

## Common setup problems

| Symptom | Check |
| --- | --- |
| UWP project unsupported / missing C++ targets | Add C++ UWP support in Visual Studio Installer. |
| SDK 22621 not found | Install that SDK, or explicitly select another version and validate it. |
| C++/WinRT props missing | Re-run preparation with network access to NuGet. |
| C++/WinRT linker version mismatch | Run preparation after Premake; native UI must use the app's generated projection. |
| zlib-ng generated headers or `gzread` symbols missing | Check CMake completion and regenerate the solution through preparation. |
| FFmpeg `linktimeoptimization` Premake error | Apply the included dependency compatibility patch. |
| Signature required for deployment | Sign the unsigned bundle with your own development certificate. |

The preserved [upstream building guide](../building.md) describes general Xenia targets. This document covers the additional UWP requirements of this fork.
