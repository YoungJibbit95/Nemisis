# Movement and weapons

After building the project rig, open **NovaCore - First Person.cmd** in the Launch folder to edit the arms directly. For both rigs in one session, open regular Studio with the secondary catalog prepared.

## First-person controls

With the project preview prepared, choose **First Person** beside the workspace tabs. Select **Body rig** to return to the operator. Each view retains its own camera and working pose. **Eyes** returns to the eye socket. **Orbit** lets you inspect the attachment from outside.

| Input over the viewport | Result |
| --- | --- |
| Right drag | Look around or orbit |
| Middle drag | Pan in orbit mode |
| Wheel | Change the eye field of view or orbit distance |
| Select a joint, then F | Follow that pivot as the pose changes |
| Home | Reset framing |
| Drag a deform joint with Bones enabled | Apply a bounded rotation on a recognized humanoid |
| Esc during a drag | Cancel that edit |

The correction is relative to the imported sample. Segment lengths and scale stay fixed. Helpers follow their parent chain. Animated humanoid takes record the source clip and time. Older takes without a source are checked against the bind pose. Keep the original file if a take is rejected.

**Save gameplay grip** writes the weapon offset separately from the animation take. Relaunch the game to test it. Verify the grip and sight alignment in play, where the runtime hand and aiming constraints run.

Test a wall run into a jump, then land into a slide. Compare speed before and after each transition. Repeat at a shallow wall angle and after a missed landing. The [movement change](https://github.com/YoungJibbit95/Nemisis/pull/222) preserves momentum across contact transitions.

Inspect weapon carry, aiming, landing and reload from the same camera. The [viewmodel update](https://github.com/YoungJibbit95/Nemisis/pull/223) changes presentation. The [M4 editor](https://github.com/YoungJibbit95/Nemisis/pull/227) separates the arm rig from the whole-body operator. Save a small offset, reopen the game and verify both hands before changing rotation. Animation takes and gameplay grip profiles use separate files.

[Handbook home](./Home.md)
