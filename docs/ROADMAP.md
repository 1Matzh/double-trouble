# Double Trouble roadmap

## In progress

- **Measure all shortarm grips.** The playable character's one-handed sweep yielded 19 fixed grips. Specs `5AAE9333` and `6AF53031` failed to draw in the sweep. Verify the new grips in Dual Wield, including first draw, aiming and weapon switches while moving. The wheel offers Dual Wield only for weapons with a measured grip.
- **Verify direct mirroring.** Compare both arms during idle, walking, running, jumping and holstering the weapon behind the back. The current build uses the right arm's live pose as the source throughout.
- **Validate both shots throughout the clip.** An ES9 test confirmed separate impacts and muzzle effects for the first five shots. Refilling the replica restored its rounds while the firing action remained blocked. Verify the native action update and shared clip count throughout the original clip and across reloads. Repeat with an automatic shortarm and verify damage per hit.

## Planned

- **Handle stock animation layers on the left arm.** Identify the extra movement from the game's idle, locomotion and action animations. Check each reproducible case with the right arm as the reference.
- **Use the native one-handed stance for longarms.** Compare carry, aim and fire with a bag or another object in the left hand when work on longarms begins.
- **Fix left-arm aiming across camera angles.** Check high, low and lateral angles while stationary, moving and releasing aim. Verify the shoulder, elbow and wrist through the full range.
- **Synchronize the left weapon's presentation.** Verify native muzzle flash and shot audio on each gun. Mirror weapon mechanisms, recoil and reload animations on the left weapon.
- **Finish the wheel's hold indicator.** Show the completed hold briefly, then clear the filled circle while the new Equip or Unequip label remains visible.
- **Play native wheel feedback audio.** Trigger the game's confirmation sound when the hold equips or unequips Dual Wield.
