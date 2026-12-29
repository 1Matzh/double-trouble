# Releasing Double Trouble

1. Set the version in `build.ps1`, `scripts/double_trouble.luau` and the native plugin metadata in `native/plugin.cpp`. Use `vX.Y.Z` for the Git tag and `double-trouble-X.Y.Z-vise.zip` for the binary asset.
2. Add `docs/releases/X.Y.Z.md` and update the README's download and release notes links. Each release note must contain **Requirements** with supported game builds, runner or platform, and required VISE features, and **What's new** with user-facing changes. Include **Known limitations** for issues still present. Update the roadmap as work changes status.
3. Run `./build.ps1 -Runner '<runner directory>'` and perform the in-game checks in [Testing](TESTING.md). Test installation from the ZIP on the supported configuration, including equipping and unequipping from both wheel cards.
4. Inspect the ZIP for the two Luau files, native plugin, player documentation and both license files. Verify that it contains no debug menus, developer tools, saves, logs, local backups or game assets. Record the SHA-256 printed by the build.
5. Create the GitHub release from the validated commit. Use the versioned Markdown file as its body and attach the built ZIP. Check the release download link after publishing.
