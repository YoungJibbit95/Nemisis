# Grass fields and frame pacing

Open a World JSON document in Studio with the Nemisis catalog. Choose **Grass** in the Asset Browser. The button uses the project's tagged palette of base patches, fine mats, tufts and small plants.

1. Choose **Open**, **Meadow** or **Dense**. Each 4 × 4 m tile uses 12, 19 or 28 ordinary mesh objects respectively. The mix includes `env_aur_erba_4m`, 1 m `env_botany_meadow_mat_1m` mats, different grass patches and scattered plants. Open plots have the most pronounced height variation.
2. Set **Width** and **Depth** from one to eight tiles each. Each step adds four metres. **Remix** changes the seed. The same seed preserves the arrangement of shared tiles when extending a field.
3. Check the object count, press **Place field** and click the centre of the first tile on flat ground. The rectangle extends along positive X and Z on one plane. Check for obstacles and changes of elevation before placing it. Undo removes the entire placement.
4. To change the field after saving and reopening, select one of its meshes and use **Grass → Resize selected**. Keep the group intact for resizing. Undo a manual edit first if Studio detects altered members.

Save the world and open it in a playtest. **F1** shows the recent frame interval graph, average FPS and milliseconds, p99, maximum, over-budget count for 165 Hz, and backend CPU and world GPU timings where available. Intervals measure successive application frame completions over a rolling window of up to 240 samples. They do not measure display scanout. Let streaming settle before comparing plots.
