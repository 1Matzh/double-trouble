param(
    [ValidateSet('ativar','desativar','status','jogar')][string]$Acao='status',
    [string]$Vodka=$env:VODKA_DIR,
    [string]$Mods=(Join-Path $PSScriptRoot 'runtime-vodka/mods')
)
$ErrorActionPreference='Stop'
if ($Acao -eq 'jogar') {
    $config=Get-Content -LiteralPath "$env:APPDATA/app.skuza.vodka/launcher-config.json" -Raw | ConvertFrom-Json
    if (!$Vodka) { $Vodka=Split-Path $config.paths.larpExe }
}
if (!$Vodka) {throw 'Informe -Vodka ou defina VODKA_DIR.'}
$packs=@((Get-Content -LiteralPath (Join-Path $Mods 'vicerpf/mods.json') -Raw | ConvertFrom-Json).mods)
if ($packs.Count -ne 1 -or $packs[0].name -ne 'double-trouble') {
    throw 'Pasta compartilhada ou pacote diferente. Use o gerenciador do ViceRPF para preservar os outros mods.'
}
$scriptPath=Join-Path $Vodka 'scripts/double_trouble.luau'
$loader=Join-Path $Mods 'vicerpf_mods.dll'
$pose=Join-Path $Vodka 'plugins/double_trouble_pose.asi'
$files=@($scriptPath,$pose,$loader)
if ($Acao -eq 'ativar') {$files=@($loader,$pose,$scriptPath)}
if ($Acao -ne 'status' -and (Get-Process -Name vodka,game_scarlett_master -ErrorAction SilentlyContinue)) {
    throw 'Feche o jogo antes de trocar o estado do Double Trouble.'
}
$todo=@()
if ($Acao -eq 'jogar') {
    foreach ($file in $files) {
        if (!(Test-Path -LiteralPath $file -PathType Leaf)) {throw "Mod inativo ou ausente em $file"}
    }
    $start=[Diagnostics.ProcessStartInfo]::new()
    $start.FileName=(Resolve-Path -LiteralPath "$Vodka/vodka.exe").Path
    $start.WorkingDirectory=Split-Path $start.FileName
    $start.UseShellExecute=$false
    $start.CreateNoWindow=$true
    $game=(Resolve-Path -LiteralPath (Join-Path $config.paths.gameDir 'game_scarlett_master.exe')).Path
    foreach ($arg in @('run',$game,'--execute','--console',$config.launch.console)) {
        $start.ArgumentList.Add($arg)
    }
    $start.Environment['LARP_MODS_DIR']=(Resolve-Path -LiteralPath $Mods).Path
    foreach ($key in 'data','cache') {
        $dir=$config.paths.($key+'Dir')
        if ($dir) { $start.Environment["LARP_$($key.ToUpperInvariant())_DIR"]=$dir }
    }
    if ($config.launch.disableNativeMods -or $start.Environment['LARP_NO_MODS'] -eq '1') {
        throw 'Mods nativos desativados. Confira as opções do Vodka.'
    }
    [Diagnostics.Process]::Start($start).Id
    return
}
foreach ($path in $files) {
    $active=Test-Path -LiteralPath $path -PathType Leaf
    $off=Test-Path -LiteralPath "$path.off" -PathType Leaf
    if ($active -eq $off) {throw "Verifique os arquivos ativo e inativo de $path"}
    if ($Acao -eq 'status') {
        [pscustomobject]@{Arquivo=$path;Ativo=$active}
    } elseif ($active -ne ($Acao -eq 'ativar')) {
        $todo+=@{From=if($active){$path}else{"$path.off"};To=if($active){"$path.off"}else{$path}}
    }
}
$changed=@()
try {
    foreach ($file in $todo) {
        Rename-Item -LiteralPath $file.From -NewName (Split-Path $file.To -Leaf)
        $changed+=$file
    }
} catch {
    foreach ($file in $changed) {
        Rename-Item -LiteralPath $file.To -NewName (Split-Path $file.From -Leaf)
    }
    throw
}
if ($Acao -ne 'status') { "Double Trouble | $Acao | $($changed.Count) arquivos alterados" }
