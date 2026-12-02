# First-person presentation · December 2026

The screenshots were captured from the native game. Start the frontend with `nemisis_game --game` from the staged game directory.

| Surface | Native capture | Review |
| --- | --- | --- |
| Deployment | [Play](deployment.jpg) | The left action stack includes map deployment, practice, loadout, private match and settings. |
| Loadout | [Armory](loadout.jpg) | Four weapon portraits come from the game models. Selecting a card updates the equipment and statistics. |
| Settings | [Settings](settings.jpg) | Category focus, grouped controls and selected-setting details are visible together. |
| Private match | [Nysa](match.jpg) | Frame 7480 shows the current map and local heading, a 0–1 score, 4:56 on the clock, 150 health and 30 rounds. |
| Developer console | [GPU timings](developer-tools.jpg) | Frame 11560 shows world normals, keyboard focus and the GPU timings in the open console. |

The Nysa private session completed 960 simulation ticks with three remotes, 38 confirmed bot hits and ten console phases. The runner reported zero remaining sessions and remote meshes after exit. The reviewed Windows Release executable had SHA-256 `665b3acf8946950b55c83346f5896000105e95b86dedbc85a32c55cc823b4e1a`. The match and console were independently inspected against the runtime log.

The original hangar artwork was generated for this project. The render scripts in `tools/blender` produce the operator and armory portraits from the local assets. The two interface typefaces and their license texts are in `assets/ui/fonts`.
