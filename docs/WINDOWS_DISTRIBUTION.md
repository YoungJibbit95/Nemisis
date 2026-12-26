# Nemisis Windows packages

## Playing

Extract `Nemisis-Launcher.zip` to a writable folder. Windows x64, Python 3.10 or later, curl and a Vulkan-capable graphics driver are required. The initial start downloads the pinned Electron runtime and verifies its SHA-256. Open `Nemisis Launcher.cmd`, choose a library folder on the desired drive and check for updates. Alternatively select the directory of an existing complete game. Use `LocalMatch.cmd` to host.

The install location is the parent of the managed Nemisis library. Keep the launcher separate from the version directories. The manager uses the active version for both the client and the server. Close the game and stop hosted matches before updating so that settings have been saved. Versions remain available for recovery and take additional disk space.

## Building and testing

Use a fresh Windows x64 checkout of the intended Nemisis revision and its pinned sibling Novacore-Engine. The toolchain is MinGW x64, CMake 3.27+, Ninja, Python 3.10+ and the Vulkan SDK with glslc. Select the `windows-portable` preset in CLion or run the following command from a development shell with the toolchain on PATH.

```powershell
& '.\Launch\Nemisis - Build Windows Package.cmd'
```

This builds the game and dedicated server in a separate Release directory, validates the archives and runs a temporary installation with a map check, settings migration, version switch and rollback. Use a fresh build directory for each release. The optional `-Development` switch permits local modifications and produces a private test archive that must never be published. Keep this archive off GitHub.

The regular CLion profiles **Nemisis - Launcher** and **Nemisis - LocalMatch Server Manager** use the playtest-vulkan preset. They rebuild both executables before starting the desktop tool.

## Publishing

Review the package contents, notices and redistribution permissions, verify the expected source revisions and smoke-test the extracted game with its version directory as working directory. Review the two file hashes from the build. Only after release approval attach the exact files `Nemisis-Windows-x64.zip` and `Nemisis-Launcher.zip` under `build/packages` to a stable GitHub Release of YoungJibbit95/Nemisis. Use a new version tag for every build. Confirm that GitHub reports the matching SHA-256 digest and size on the game asset. The script never uploads or publishes.

The launcher checks the latest stable release on request. Source pushes, drafts, prereleases and the generated source archives do not install game code. An update installs a new version without replacing the open executable. The bootstrap ZIP itself is updated separately.
