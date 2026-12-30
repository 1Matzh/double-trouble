# Double Trouble

Dual wield supported sidearms in GTA VI story mode. Equip Dual Wield directly from the weapon wheel on the weapon you already carry.

## Requirements

- GTA VI story mode, game build **1.0.2.1** on Windows x64. Tested with the Vodka runner.
- [VISE 1.1.0 for Windows](https://github.com/letilav0/VISE/releases/tag/v1.1.0) with the Luau plugin enabled.

## Install

1. Install VISE into your runner and close the game.
2. From the [0.1.0 release](https://github.com/1Matzh/double-trouble/releases/tag/v0.1.0), download `double-trouble-0.1.0-vise.zip`.
3. Copy the ZIP's `scripts` and `plugins` folders into the runner folder beside its executable. Merge them with the existing folders so the files land at these paths:

   ```text
   scripts/double_trouble.luau
   scripts/lib/shortarm_variants.luau
   plugins/double_trouble_pose.asi
   ```

4. Launch the game and load story mode.

## Use

1. Open the weapon wheel and highlight a supported sidearm. This release includes measured grips for 19 base sidearms and 45 stock unique configurations.
2. Hold **V** on **Equip Dual Wield** beside **Drop**. The label switches when the hold completes.
3. Close the wheel on that sidearm to draw it in both hands. Repeat on **Unequip Dual Wield** to turn the mode off.

Each weapon instance has its own setting for the current session. The left hand mirrors the live right-arm pose while it is free. The second weapon fires from its own muzzle, while the game manages ammo and reloading through the original weapon. The copy disappears during interactions that need the left hand and returns when the hand is free.

## Roadmap

- Extend weapon animation and effects support across sidearms.
- Reduce extra left-arm motion from stock animations and fix the remaining aiming deformation at extreme angles.
- Finish the wheel's hold-indicator reset and add the game's confirmation sound.
- Measure the two remaining sidearm specs and verify grips across base and unique variants.
- Investigate the native one-handed stance for longarm support.

See the [full roadmap](docs/ROADMAP.md) and [0.1.0 release notes](docs/releases/0.1.0.md) for details and known limitations.

## Uninstall

Close the game and remove the three files listed under [Install](#install). For a temporary disable, the repository's `double-trouble.ps1` utility can disable the entry script and native plugin. Pass `-Runner` with the runner directory or set `VODKA_DIR`, then run `./double-trouble.ps1 -Action Disable`. Use `-Action Enable` to restore them.

## Build

Use PowerShell 7, Python 3, MSVC x64 with C++20 and the Windows SDK. Put `luau.exe` and `luau-compile.exe` in `.dev/bin/` and the VISE source tree with its SDK and script validator in `.dev/VISE-HEAD/`.

```powershell
$env:VODKA_DIR = 'D:\Games\Vodka'
./build.ps1
```

The build checks the Luau calls against the runner's native profile, runs the wheel, calibration and native tests, and bundles the installable files in `dist/`. See [Testing](https://github.com/1Matzh/double-trouble/blob/main/docs/TESTING.md) for coverage and in-game checks and [Releasing](https://github.com/1Matzh/double-trouble/blob/main/docs/RELEASING.md) for the release checklist.

## Contributing

Use the [issue forms](https://github.com/1Matzh/double-trouble/issues/new/choose) to report a bug or suggest an improvement. See the [contribution guide](https://github.com/1Matzh/double-trouble/blob/main/CONTRIBUTING.md) for how to submit and test a pull request.

## License

Copyright © 2026 1Matzh. Double Trouble is distributed under the [Double Trouble Code Use and Contribution License](LICENSE). It allows personal play and contributions to this project. Selling, redistributing or using the covered code in another project requires prior written permission. The VISE SDK is [MIT-licensed](LICENSE-VISE.txt).
