# Double Trouble roadmap

## In progress

- **Verify the shortarm grips in play.** The fixed mounts now use measurements for 19 base shortarms and 45 unique configurations. Compare base and unique weapons that share a spec while switching between them. Specs `0x5AAE9333` and `0x6AF53031` remain pending because the calibration run could not draw them. [Calibration coverage](https://github.com/1Matzh/double-trouble/blob/main/docs/TESTING.md#calibration-coverage-on-1021)
- **Verify direct mirroring.** Compare both arms during idle, walking, running, jumping and holstering the weapon behind the back. The current build uses the right arm's live pose as the source throughout.

## Planned

- **Handle stock animation layers on the left arm.** Identify the extra movement from the game's idle, locomotion and action animations. Check each reproducible case with the right arm as the reference.
- **Use the native one-handed stance for longarms.** Compare carry, aim and fire with a bag or another object in the left hand when work on longarms begins.
- **Fix left-arm aiming across camera angles.** Check high, low and lateral angles while stationary, moving and releasing aim. Verify the shoulder, elbow and wrist through the full range.
- **Extend weapon animation and effects support.** Verify firing and reload animations, muzzle flash, recoil and shot audio across supported shortarms.
- **Finish the wheel's hold indicator.** Show the completed hold briefly, then clear the filled circle while the new Equip or Unequip label remains visible.
- **Play native wheel feedback audio.** Trigger the game's confirmation sound when the hold equips or unequips Dual Wield.
