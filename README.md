# Double Trouble

An experimental story-mode mod for GTA VI 1.0.2.1 on Windows. It runs on VISE 1.1.0 with the Luau and HUD overlay features enabled. [VISE 1.1.0](https://github.com/letilav0/VISE/releases/tag/v1.1.0)

## Use

1. Open the weapon wheel and highlight a supported shortarm. This build supports 19 shortarm specs with measured grips.
2. Hold **V** for about half a second in the main wheel.
3. Close the wheel to draw the shortarm normally. Repeat these steps on the same weapon to turn the mode off.

The second weapon is a temporary copy. The game still manages wheel selection, ammo and reloading for the original. An experimental projectile hook uses confirmed right-hand shots to fire from the left muzzle. The left hand mirrors the current right-hand pose while free. Item interactions temporarily hide the copy.

On eligible shortarms in the main wheel, the game's prompt strip shows **Equip Dual Wield** or **Unequip Dual Wield** beside **Drop**, with the native hold button for **V**. The command changes as soon as the hold completes. Close the wheel on that weapon to apply the change.

Each shortarm instance has its own Dual Wield setting during the session. Two weapons of the same model can have different settings. The settings reset when the mod unloads, the player dies or a loading transition clears the active character. The mod creates no inventory entries or save data. Saves made with an older armory-based build may already contain its items. Use a save from before that build when removing the legacy catalog, or keep a backup of that save and the old catalog. This version leaves those saves alone.

Press **F3** for the skeleton, joint measurements and logging. The mod UI and logs are in English.

See [the roadmap](docs/ROADMAP.md) for the current test work and planned fixes.

## Install

With the game closed, copy `scripts/double_trouble.luau` and `plugins/double_trouble_pose.asi` from the build ZIP into the matching directories beside the runner executable. For a local build, copy the script from this repository and the plugin from `dist/`. Disable the standalone Double Trouble ViceRPF catalog from older versions. No catalog or game archive is required.

Set `VODKA_DIR` to use `./double-trouble.ps1 -Action Status`, `-Action Disable` or `-Action Enable` with the game closed. The utility manages only the mod script and plugin.

## Build

Use PowerShell 7, Python 3, MSVC x64 with C++20 and the Windows SDK. Put `luau.exe` and `luau-compile.exe` in `.dev/bin/` and the VISE source tree with its SDK and script validator in `.dev/VISE-HEAD/`.

```powershell
$env:VODKA_DIR = 'D:\Games\Vodka'
./build.ps1
```

The build checks the Luau calls against the runner's native profile, runs the wheel and pose tests, and bundles the installable files in `dist/`. See [Testing](docs/TESTING.md) for coverage and the in-game checks.

## License

[GPL-3.0-or-later](LICENSE). The VISE SDK is [MIT-licensed](LICENSE-VISE.txt).
