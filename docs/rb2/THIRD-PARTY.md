# Third-party attribution

## Emulator

This branch derives from [danprice142/xenia-canary-uwp](https://github.com/danprice142/xenia-canary-uwp), based on [Xenia Canary](https://github.com/xenia-canary/xenia-canary) and [Xenia Project](https://github.com/xenia-project/xenia). Original source headers, Git history and the root [BSD 3-Clause license](../../LICENSE) are retained.

## Dependencies

Submodule URLs and pinned revisions are defined in [`.gitmodules`](../../.gitmodules) and the Git tree. Each dependency retains its own copyright and license, including FFmpeg, zlib-ng, C++/WinRT and Microsoft runtime components. A checkout of a dependency's source includes its applicable license files.

The release includes the Microsoft-signed `Microsoft.VCLibs.x64.14.00.appx` runtime needed by this application. Its publisher signature and runtime identity were checked during preparation. Microsoft's component terms continue to apply; the emulator license does not relicense it.

The C++/WinRT package is restored from the official NuGet feed at a fixed version, with a catalog SHA512 check. The FFmpeg patch in `tools/rb2/patches` changes one Premake build setting; it does not replace FFmpeg's license.

## Screenshots and names

The Dragon Ball: Raging Blast 2 screenshots were extracted from the tester's supplied gameplay captures to document emulator behavior. Game artwork, characters and trademarks belong to their respective rights holders. These images are not covered by the emulator's BSD source license.

The banner in `docs/rb2/images/banner.svg` was created for this repository. It is supplied under the root BSD license and does not reproduce the game's logo.

No game archive, game executable or raw GPU trace is included in the community release or new source files.
