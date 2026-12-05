# A1 support-hand wall contact — draft

The local first-person A1 rig can direct its support palm toward a confirmed left wallrun panel. The motor supplies the collider identity. The presentation reads the finite box face, checks the side, height and arm reach, and adjusts the left wrist, fingers and elbow. The firing hand keeps its equipment target. The normal two-hand pose remains in use when the target exceeds the reach or extent checks. ADS, firing and reload have priority in the game integration.

## Measured on the cooked A1 rig

The regression imports the production A1 arms and M4 into the existing skeletal evaluator. It places a 180 mm half-width wall box beside the player and checks the highest world X coordinate of deformed vertices carrying more than 50% left-hand or left-arm joint weight. It also checks the right grip residual and compares the entire mesh after moving the wall beyond reach.

| Version | Palm surface | Deepest measured left-arm vertex |
|---|---:|---:|
| Before wall contact | 445.614 mm clear | 151.982 mm clear |
| Wrist contact with the equipment elbow pole | 0.055 mm inside | 96.605 mm inside at the forearm |
| Wall contact with the elbow guided into free space | 0.055 mm inside | 0.191 mm inside at the thumb |

The right-hand socket remained within 1 mm of the M4 grip. The far-wall pose matched the ordinary two-hand pose within 0.01 mm at every vertex. The Windows Release game and hand-constraint test use NovaCore `062b9e6e4f4c64878a210ce0d1400a0344f3f788`. Run `ctest -R ^nemisis_player_hand_constraints_tests$ --output-on-failure` in a build configured with hand IK.

## Outstanding gameplay acceptance

The numerical fixture covers one side, heading and settled pose. Before merging, record the actual A1 first-person camera approaching the left face of a runnable wall, entering and leaving contact, and interrupting it with ADS, firing and reload. Check the transition, wrist orientation, visible finger surfaces and elbow silhouette. Run the normal game suite on the integration revision. The camera comparison in the separate camera package depicts a jump and provides no visual evidence for this wall contact.
