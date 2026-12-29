# Testing Double Trouble

## 0.7.0-dev weapon wheel

The Luau fixture verifies the immediate command change at the end of the V hold, early release, holding through the toggle, toggling twice with the wheel open, and confirming the selected weapon after the wheel closes. It checks that the footer command clears when entering the Items tab or Customize, closing the wheel, or unloading the script. It rejects unexpected inventory mutations and verifies that only the replica is attached to the left hand. The C++ tests exercise the mirrored pose without writing to the original right-arm or shared skeleton channels.

The game confirms the selected weapon instance when the wheel closes. The C++ wheel observer forwards the native highlight and Customize state when it recognizes the QuickSelect model. The Luau script uses the cursor and controller inputs as a fallback when the model is unavailable. An in-game test confirmed that **V** equips and unequips Dual Wield with several shortarms.

### Native wheel investigation

The VISE game-script trace captured 464 UI binding notifications as the wheel opened and the selection moved. The wheel uses binding `0xAAE9639C` with model class `0x9010666B` and slot class `0x03E58BAA` on build 1.0.2.1. The model's field at `+0xFC` tracked changes to the highlight. The dynamic list under the focused weapon's details contains the four stat bars.

The live ES9 test confirmed that holding Shift opens Customize within QuickSelect. Keyboard focus remains on the weapon and the model byte at `+0x18C` changes from zero to one. The game reports the same UI binding throughout. The footer exposes Space to unequip the suppressor and R to return. The return transition resets the byte and restores the wheel actions. Double Trouble uses that byte to clear its footer command during Customize.

The wheel's `dropPrompt` is declared in `hud_quick_select/screens/hud_quick_select_host` (`f2a55efb7176944c.zmt`) and the regular weapon subscreen prefab (`60c5368acff02ac6.zmt`). The decoded layouts identify the nodes modified in the previous experiment as the reserve ammunition counter and loot-bag icons. The recovery build restored those elements.

The native prompt layout (`91d30419126428b0.zmt`) binds `SP_PromptStrip` to `PromptRegistry.PromptStrip.Prompts`. Double Trouble uses the game's own registrar to add a separate entry before the strip refreshes. It uses the priority of the stock Drop action when available. The entry names the View glyph directly. Vodka maps it to **V** with the default View binding. A dedicated prompt ID lets the native icon manager receive the fraction from the same half-second timer that confirms the command. The fraction resets on release. The matching weapon's setting is applied when the wheel closes.

Look for `[DTfooter] native PromptRegistry command hook ready` at startup and the corresponding registration when highlighting a shortarm. The Luau fixture verifies the command state and hold behavior. Check the position and visibility of the text in the running game.

### In-game checks

- In an original save, place an ES9 Quarter Mile and a Wortham W-10 into the normal shortarm slots. Check that the wheel and the ammunition counters are visible. Highlight either weapon and check that **Equip Dual Wield** and the native **V** button appear beside **Drop**. Hold **V** and keep the wheel open. The prompt should switch to **Unequip Dual Wield** immediately. Close the wheel on that weapon and check that it appears in both hands.
- Toggle off with the same input. Equip other weapons normally and confirm that their visibility and selection still work. Hold **V** on one shortarm, then close the wheel on a different slot. The mode should stay as it was.
- Equip two instances of the same shortarm model. Turn on Dual Wield for one and verify that the other retains its own setting. While Customize is open, **V** should leave the game controls and the Dual Wield settings alone.
- With the mode active, pick up an object into the left hand. The copy should disappear during the interaction and return when the hand is free.
- Enable Dual Wield on the ES9 Quarter Mile and Wortham W-10. Switch between them while walking or running. The left replica should attach as soon as it is ready and the hand is available. `[DTgrip]` logs the fixed transform once per attachment. Highlight an unmeasured shortarm and verify that the Dual Wield command is absent.
- Walk, run, sprint and return to a walk with Dual Wield enabled. Check that the left arm mirrors the current right-arm pose throughout. `[DTpasses]` records which evaluation stages applied the mirror.
- Aim at different heights and angles, both standing and walking, then release aim. Check that both barrels point forward at the target and the left hand stays on its side during the release. `[DTaim]` logs aim, release and wrist clearance corrections.
- With Infinite Clip disabled, fire at least eight spaced shots into a clean wall with Dual Wield active and the player stationary. Verify that paired impacts and original clip consumption continue beyond the replica's fifth shot. Repeat after an ordinary reload and with the left hand occupied.
- In `[DTfire]`, compare `confirmed` native right shots with `left` accepted replay requests. `clipSync` counts copies of the stock round count to the temporary replica, and `ready` counts transitions back to a ready action. `rightClip` and `leftClip` show the last observed counts. `animRight` and `animLeft` show whether the engine created an animation controller for each weapon. A hitscan shot can be accepted with `projectile=0`. Verify impacts visually. The remaining counters identify a blocked magazine update, native refusals, incompatible input, invalid weapons or geometry, and faults.
- Save, close the game, temporarily disable the mod and load the same save. The stock weapons should remain in their slots. Use an original save for this test because older experimental builds added inventory instances.

Look for `[Double Trouble] Dual Wield enabled`, `[DTreplica] temporary copy ready`, and `[DTpose] shortarm right -> left` in `vise.log`. A read-only in-game probe confirmed that the ES9 replica was attached, drawable and visible after the script enabled visibility. The right-hand entity remained the original weapon. A second in-game check confirmed the replica and pose after changing the Luau setting to use the weapon instance. The same-model distinction was covered by the Luau fixture.

### Automatic shortarm measurements

Copy `tools/measure_shortarm_grips.luau` into the runner's `scripts/` directory for a disposable story save. Hold a bag in the left hand, stand still in free roam with the weapon lowered and select **F3 → Run shortarm grip test**. The same row cancels a running test. The probe equips each shortarm on the playable character. It uses owned weapons where possible and may replace carried weapons when granting a new one. Samples require the original bag to remain in the left hand, separate wrists and a stable neutral pose. Review the `[DTcalibrate]` results and their one-hand stance before adding approved transforms to the release table.
