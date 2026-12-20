#requires -Version 7.0
param([string]$Runner=$env:VODKA_DIR)
$ErrorActionPreference='Stop'
if (!$Runner) { throw 'Informe -Runner ou defina VODKA_DIR.' }
$profile=Join-Path (Resolve-Path -LiteralPath $Runner).Path 'profiles/natives.1.0.2.1.json'
Push-Location $PSScriptRoot
try {
    $scriptFile='scripts/double_trouble.luau'
    & .dev/bin/luau-compile.exe --null $scriptFile
    if ($LASTEXITCODE) { throw 'Luau compile' }
    python tools/validate_vise.py --strict --natives $profile $scriptFile
    if ($LASTEXITCODE) { throw 'VISE ABI' }
    $test=Get-Content tests/vise_test.luau -Raw
    $test.Replace('-- SCRIPT --',(Get-Content $scriptFile -Raw)) | Set-Content .dev/vise_test.luau -Encoding utf8NoBOM
    & .dev/bin/luau.exe .dev/vise_test.luau
    if ($LASTEXITCODE) { throw 'VISE tests' }

    & ./native/build.cmd
    if ($LASTEXITCODE) { throw 'Pose tests or plugin build failed' }
    # Explicit paths keep local builds, saves and extracted assets out of the archive.
    $files=@(
        '.gitignore','.gitattributes','README.md','LICENSE','LICENSE-VISE.txt',
        'build.ps1','double-trouble.ps1','docs/TESTES.md',$scriptFile,
        'native/build.cmd','native/plugin.cpp','native/pose.hpp','native/item_probe.hpp','tests/pose_test.cpp',
        'tests/vise_test.luau','tools/validate_vise.py','tools/build_catalog.py',
        'tools/build_icons.ps1','tools/verify_armory.ps1',
        'tools/build_clips.py','tools/inspect_move.py','tools/mirror_clips.cpp','tools/mirror_clips.cmd',
        'tools/clip_reader/Cargo.toml','tools/clip_reader/Cargo.lock','tools/clip_reader/src/main.rs'
    )
    New-Item -ItemType Directory -Force dist | Out-Null
    $out=Join-Path $PSScriptRoot 'dist/double-trouble-0.6.0-dev-vise.zip'
    $stream=[IO.File]::Create($out)
    try {
        $zip=[IO.Compression.ZipArchive]::new($stream,[IO.Compression.ZipArchiveMode]::Create)
        try {
            foreach ($file in $files) {
                [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip,(Join-Path $PSScriptRoot $file),$file) | Out-Null
            }
        } finally { $zip.Dispose() }
    } finally { $stream.Dispose() }
    Get-FileHash $out
} finally { Pop-Location }
