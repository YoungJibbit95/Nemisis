# MOV24 · Running along building walls

Builds on [UI23 #191](https://github.com/YoungJibbit95/Nemisis/pull/191) at f8bd4875cdbad751a5badd3532a86fb1df5b50bd. Both NovaCore pins stay at 0f672bf7ffe1d6932c260fea772936720a23185e.

Sprint parallel to a wall, stay close and jump. The operator engages the wall in the air with enough tangential speed. Jump again to push off. The north arcade east of the entrance in Aurelia has a seven-metre facade along X. The gameplay and match paths use the same fixed-step motor.

Regular solid walls and tall cover qualify on a vertical side at least 2.4 m long and 2 m high, with material at hip height. The face is measured in box-local axes. Floors, ramps, thin ends and short posts remain ineligible. Authored boxes retain their walkable tops and mantle policy. Explicit WallRun panels keep their existing behavior. Decoration needs a solid collider. The glove follows a confirmed greybox contact and releases when contact is lost. Standalone physics proxies have no greybox hand anchor.

The 60 Hz match motor regression failed before this change. It now covers sprint, jump, wall travel, push-off and landing plus a narrow post on the same route. The real park walk checks 25 swept contacts across the north arcade. The Release world, collision, hand and match tests passed. Next check corner transitions on additional authored buildings with two live clients.
