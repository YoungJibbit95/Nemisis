# NovaCore Studio for Windows

Install a trusted, tested CLion **playtest-vulkan** Release for the current Windows user. This developer app works against the original Nemisis project. It needs that checkout and its generated Vulkan shaders. It does not fetch code, build, install drivers, schedule background updates, run agents, change policy or request elevation.

## First install

1. Use Windows x64, Python 3.10+ with the Windows Python launcher and Windows PowerShell with WScript.Shell available. Use a local checkout, user profile and Start menu without links, junctions or percent signs. Use the same user for all operations.
2. Finish building and testing **nemisis_studio_dev** with the CLion preset, including the APP46 font deployment. Keep the build idle. Close installed Studio and game instances before any changes. Back up work before editing maps.
3. Double-click **Launch → NovaCore - Studio Setup.cmd** and select **Inspect build**. Compare the hashes with your accepted build. Inspect checks file structure and reports identities. Only the release owner can attest that those exact bytes passed acceptance.
4. Choose **Install**, then **Validate**. The equivalents from the Nemisis root in PowerShell are

```powershell
$setup = '.\Launch\NovaCore - Studio Setup.cmd'
& $setup inspect
& $setup install
& $setup validate
```

For scripts, check the exit code of each operation before continuing. The direct entry point is
```
py -3 -I -B tools\studio\studio_setup.py validate
```

Open **NovaCore Studio** from the current user's Start menu. **NovaCore Studio** opens Nysa Sample Bay. **Aurelia** opens World Studio, **Assets** opens Content and **Animation** opens the animation workspace on Aurelia. **Play Aurelia** starts the installed game. The editor's Play Map uses that game and requires a saved map. All shortcuts use the checkout as working directory. Maps and the asset catalog are live, including private edits. Use Save As for experiments. Setup never copies, replaces or removes project data.

## Maintenance

* After each accepted build, run **Inspect build**, **Update**, then **Validate**. The installer checks the two native executables, both sets of MinGW DLLs, the Ozz notice, all 46 SPIR-V files and both Studio fonts with notices and provenance. Runtime files and a SHA-256 receipt live under Local AppData in `Programs\NovaCore Studio\current`. Updates stage a new copy and keep one previous version. An identical update preserves the rollback slot.
* **Rollback** swaps current and previous. It does not roll back maps, animations, settings or the checkout. The renderer currently embeds the absolute CLion shader directory `build/playtest-vulkan/Novacore-Engine/generated/novacore/shaders`. Keep that output intact. Validate after any rebuild and before launching. When shaders differ, restore the matching accepted build first. The installed shader copy is an integrity reference. Shortcuts launch the executables directly and do not enforce this check.
* **Validate** checks project entry files, installed hashes, shortcut contents, ownership and live shader parity. It does not run either application. The receipt detects changes, not malicious replacements by another process with your own privileges. Use a trusted build and profile.
* **Uninstall** removes the checked runtime slots and the five owned shortcuts. Personal layouts in Local AppData under `NovaCore Studio\Layouts` remain for reinstall. Uninstall before moving the project.
* Setup refuses collisions, changed files, unexpected contents and redirected paths. Preserve any user files separately and restore missing or changed owned files from a known good backup before retrying. Do not edit the receipt. Ordinary activation errors reverse completed renames. A power loss, file lock or cleanup failure can leave `.studio-<id>` directories beside the install or menu folder. Stop, preserve these folders and compare receipts before recovery. Never delete an unverified directory. Keep setup and launches serialized.

## CPU regression

Run on Windows from the project root using a private desktop. This creates temporary dummy project and profile directories with real Shell links and inert test binaries.

```powershell
py -3 -B tools/run_background_test.py --log build/studio-setup.log --audit build/studio-setup.audit.json -- python.exe -B -s tools/studio/test_studio_setup.py
```
