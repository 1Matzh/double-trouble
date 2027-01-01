# Testing Double Trouble

## Weapon wheel

The Luau fixture verifies the immediate command change at the end of the V hold, early release, holding through the toggle, toggling twice with the wheel open, and confirming the selected weapon after the wheel closes. It checks that the footer command clears when entering the Items tab or Customize, closing the wheel, or unloading the script. It rejects unexpected inventory mutations and verifies that only the replica is attached to the left hand. The C++ tests exercise the mirrored pose without writing to the original right-arm or shared skeleton channels.

The game confirms the selected weapon instance when the wheel closes. The C++ wheel observer forwards the native highlight and Customize state when it recognizes the QuickSelect model. The Luau script uses the cursor and controller inputs as a fallback when the model is unavailable. The mod uses the stock draw to associate the confirmed card with its inventory GUID and remembers that order for the current pair of weapons. An in-game test confirmed that **V** equips and unequips Dual Wield with several sidearms.

### Native wheel investigation

The VISE game-script trace captured 464 UI binding notifications as the wheel opened and the selection moved. The wheel uses binding `0xAAE9639C` with model class `0x9010666B` and slot class `0x03E58BAA` on build 1.0.2.1. The model's field at `+0xFC` tracked changes to the highlight. The dynamic list under the focused weapon's details contains the four stat bars.

The live ES9 test confirmed that holding Shift opens Customize within QuickSelect. Keyboard focus remains on the weapon and the model byte at `+0x18C` changes from zero to one. The game reports the same UI binding throughout. The footer exposes Space to unequip the suppressor and R to return. The return transition resets the byte and restores the wheel actions. Double Trouble uses that byte to clear its footer command during Customize.

The wheel's `dropPrompt` is declared in `hud_quick_select/screens/hud_quick_select_host` (`f2a55efb7176944c.zmt`) and the regular weapon subscreen prefab (`60c5368acff02ac6.zmt`). The decoded layouts identify the nodes modified in the previous experiment as the reserve ammunition counter and loot-bag icons. The recovery build restored those elements.

The native prompt layout (`91d30419126428b0.zmt`) binds `SP_PromptStrip` to `PromptRegistry.PromptStrip.Prompts`. Double Trouble uses the game's own registrar to add a separate entry before the strip refreshes. It uses the priority of the stock Drop action when available. The entry names the View glyph directly. Vodka maps it to **V** with the default View binding. A dedicated prompt ID lets the native icon manager receive the fraction from the same half-second timer that confirms the command. The fraction resets on release. The matching weapon's setting is applied when the wheel closes.

Look for `[DTfooter] native PromptRegistry command hook ready` at startup and the corresponding registration when highlighting a sidearm. The Luau fixture verifies the command state and hold behavior. Check the position and visibility of the text in the running game.

### In-game checks

- In an original save, place an ES9 Quarter Mile and a Wortham W-10 into the normal sidearm slots. Check that the wheel and the ammunition counters are visible. Highlight either weapon and check that **Equip Dual Wield** and the native **V** button appear beside **Drop**. Hold **V** and keep the wheel open. The prompt should switch to **Unequip Dual Wield** immediately. Close the wheel on that weapon and check that it appears in both hands.
- Toggle off with the same input. Equip other weapons normally and confirm that their visibility and selection still work. Hold **V** on one sidearm, then close the wheel on a different slot. The mode should stay as it was.
- Equip two instances of the same sidearm model. Turn on Dual Wield for one and verify that the other retains its own setting. While Customize is open, **V** should leave the game controls and the Dual Wield settings alone.
- With Dual Wield enabled, collect a different sidearm from the car and test both cards. Physical holsters can switch positions while the weapon cards keep their order. The replacement should have its own setting. Hold **V** while highlighting the same card through the close, then check the drawn weapon. Verify that switching focus before closing discards the pending choice. When the stock draw corrects the holster order, `[DTwheel]` records the card and confirmed weapon spec.
- With the mode active, pick up an object into the left hand. The copy should disappear during the interaction and return when the hand is free.
- Enable Dual Wield on the Mustang, Kalinga and W-10. Switch between them while walking or running as Jason and Lucia. `[DTgrip]` should show `result=settled` followed by `source=native-socket`. If the log shows `result=waiting`, keep the same sidearm drawn and verify that the replica appears after the grip settles. Check that the mount stays fixed once attached and that switching weapons or disabling Dual Wield cancels a pending capture.
- Repeat with a base ES9 and the Quarter Mile. The log should report `variant=00000000` for the base weapon and `variant=F823D5F4` for the Quarter Mile. Highlight an unsupported sidearm and verify that the Dual Wield command is absent.
- Walk, run, sprint and return to a walk with Dual Wield enabled. Check that the left arm mirrors the current right-arm pose throughout. `[DTpasses]` records which evaluation stages applied the mirror.
- Aim at different heights and angles, both standing and walking, then release aim. Check that both barrels point forward at the target and the left hand stays on its side during the release. `[DTaim]` logs aim, release and wrist clearance corrections.
- With Infinite Clip disabled, fire at least eight spaced shots into a clean wall with Dual Wield active and the player stationary. Verify that paired impacts and original clip consumption continue beyond the replica's fifth shot. Repeat after an ordinary reload and with the left hand occupied.
- In `[DTfire]`, compare `confirmed` native right shots with `left` accepted replay requests. `clipSync` counts copies of the stock round count to the temporary replica, and `ready` counts transitions back to a ready action. `rightClip` and `leftClip` show the last observed counts. `animRight` and `animLeft` report a weapon runtime pointer. Use `[DTweaponAnim]` and the rendered models to check animation. A hitscan shot can be accepted with `projectile=0`. The other counters identify a blocked magazine update, native refusals, incompatible input, invalid weapons or geometry, and faults.
- Watch the slide or cylinder after each hit. `[DTweaponAnim]` counts matched drawable rigs, right and left pose evaluations, and changed replica bones during the 300 ms after each accepted left shot. `copied` counts left pose evaluations that changed a bone. `rejected` counts left pose evaluations without a fresh matching right pose or with an incompatible layout. A positive count needs a visual check that the mechanism actually moved. Keep the stock magazine count and a fixed grip under observation while switching weapons and repeating the test.
- Save, close the game, temporarily disable the mod and load the same save. The stock weapons should remain in their slots.

Look for `[Double Trouble] Dual Wield enabled`, `[DTreplica] temporary copy ready`, and `[DTpose] right -> left` in `vise.log`. A read-only in-game probe confirmed that the ES9 replica was attached, drawable and visible after the script enabled visibility. The right-hand entity remained the original weapon. A second in-game check confirmed the replica and pose after changing the Luau setting to use the weapon instance. The same-model distinction was covered by the Luau fixture.

### Longarm development capture

Copy `tools/observe_longarms.luau` to the runner's `scripts/` directory while testing. The probe is read-only and logs to `[DTlongarm]` in `vise.log`. Highlight each longarm on the native weapon wheel, then draw it. The wheel trace compares native focus to the inventory specs and objects at attachment points 9 and 10.

1. Carry two longarms and one sidearm. Highlight each longarm card and hold **V**. Close the wheel on the highlighted card and look for a second model of the drawn weapon in the left hand. Switch between cards and check that each keeps its own setting.
2. Draw the sidearm and activate its Dual Wield setting while a stock longarm occupies the left hand. Check that the other longarm stays visible on the back. Unequip Dual Wield and check that the game can show the carried longarm again. Look for the hide and restore transitions under `[DTcarry]`.
3. With Dual Wield active, hold a bag in the left hand. Check that the replica yields to the bag and returns when the hand is free. Repeat with the bag on the character's back alone.
4. With one longarm, compare standing, walking, aiming, firing and reloading with an empty left hand, with a bag in the left hand, and with Dual Wield active. Check the right arm after releasing aim and after the reload finishes. The lowered stance should match the bag test while Dual Wield is active. Removing Dual Wield should restore the stock pose. `[DTonehand]` logs the per-hand timer and native stance requests separately.

The pose trace reports the right-hand attachment and bone positions relative to the ped. The carry trace identifies the entity in the left hand and the three stock weapon points used to distinguish a carried longarm from other items. For a lowered-stance comparison, use the same rifle in each condition and leave it lowered for at least three seconds after releasing aim. `[DTonehandProbe]` records the native stance, hand timers, motion selectors and weapon offset flag across that transition. `[DTonehand]` reports the lowered controller's hand control reads, including when a stock prop leaves the control unbound and when Dual Wield uses the same state. Remove the probe after the capture.

### Development grip comparison

For development, copy `tools/measure_shortarm_grips.luau` into the runner's `scripts/` directory and install `scripts/lib/shortarm_variants.luau`. On a disposable story save, hold a bag in the left hand, stand still in free roam with the weapon lowered and press **F3**. Press **F3** again to cancel a running test. Remove the measurement script when done.

The probe enumerates sidearm specs and their stock unique configurations for comparison with the native mount. The base pass can use owned weapons. Each unique configuration requests a fresh base weapon, retires its preceding test copy if still carried, and identifies the new copy by its holstered object and inventory GUID. The probe draws the copy and confirms its identity in the hand before changing components. The scan may replace carried weapons. If the base pass recognizes an equipped unique configuration, it labels the measurement with that variant. Samples require the original bag to remain in the left hand, separate wrists and a stable neutral pose. The probe reports measurements in `[DTcalibrate]`.

#### Calibration coverage on 1.0.2.1

The original F3 run yielded **64 of 66** measurements. It captured 19 base sidearms and all 45 queued unique sidearm configurations, each on a confirmed fresh weapon instance. The mod identifies a unique gun by its variant marker or its full stock component set.

| Unmeasured spec | DTcalibrate result |
| --- | --- |
| `0x5AAE9333` | The weapon did not draw. |
| `0x6AF53031` | The weapon did not draw. |

Dual Wield remains unavailable for these two specs pending draw verification.
