# A1 support-hand wall contact

The local first-person A1 rig can direct its support palm toward a confirmed left wallrun panel. The motor supplies the collider identity. The presentation reads the finite box face, checks the side, height and arm reach, and adjusts the left wrist, fingers and elbow. The firing hand keeps its equipment target. The normal two-hand pose remains in use when the target exceeds the reach or extent checks. ADS, firing and reload have priority in the game integration.

The current local and predicted game paths use the same confirmedSupportWall and applyTraversalContacts functions. The shared solver from 1732cb2 owns the wrist, elbow and fingers. This regression uses that solver directly, preserving the later contact, withdrawal, weapon and match presentation changes. No additional panel ID or parallel IK path is required.

## Measured on the cooked A1 rig

The regression imports the production A1 arms and M4 into the existing skeletal evaluator. It places a 180 mm half-width wall box beside the player and checks the highest world X coordinate of deformed vertices carrying more than 50% left-hand or left-arm joint weight. It also checks the right grip residual and compares the entire mesh after moving the wall beyond reach.

| Version | Palm surface | Deepest measured left-arm vertex |
|---|---:|---:|
| Before wall contact | 445.614 mm clear | 151.982 mm clear |
| Wrist contact with the equipment elbow pole | 0.055 mm inside | 96.605 mm inside at the forearm |
| Original prototype with elbow guidance | 0.055 mm inside | 0.191 mm inside at the thumb |
| Integrated shared solver on 2d0043a | 0.945 mm clear | 0.945 mm clear at the palm |

The right-hand socket remained within 1 mm of the M4 grip. A distant panel produced the ordinary pose within 0.01 mm at every vertex. After a solved contact, the same unreachable face never renewed it. The arm rejoined an independent control mesh within 0.01 mm after eight ticks at 60 Hz. The integrated CPU check used the R37 NovaCore candidate based on `92c8ceb2cb3d9f38b5715e902e04c416bf5ec835`. Run `ctest -R ^nemisis_player_hand_constraints_tests$ --output-on-failure` in a build configured with hand IK.

## Outstanding gameplay acceptance

The numerical fixture covers one side, heading and settled pose. Before merging, record the actual A1 first-person camera approaching the left face of a runnable wall, entering and leaving contact, and interrupting it with ADS, firing and reload. Check the transition, wrist orientation, visible finger surfaces and elbow silhouette. Run the normal game suite on the integration revision. The camera comparison in the separate camera package depicts a jump and provides no visual evidence for this wall contact.
