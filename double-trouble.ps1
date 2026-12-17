param(
    [ValidateSet('ativar','desativar','status')][string]$Acao='status',
    [string]$Vodka=$env:VODKA_DIR,
    [string]$Mods=(Join-Path $PSScriptRoot 'runtime/mods')
)
$ErrorActionPreference='Stop'
if (!$Vodka) {throw 'Informe -Vodka ou defina VODKA_DIR.'}
$packs=@((Get-Content -LiteralPath (Join-Path $Mods 'vicerpf/mods.json') -Raw | ConvertFrom-Json).mods)
if ($packs.Count -ne 1 -or $packs[0].name -ne 'double-trouble') {
    throw 'Pasta compartilhada ou pacote diferente. Use o gerenciador do ViceRPF para preservar os outros mods.'
}
$scriptPath=Join-Path $Vodka 'scripts/double_trouble.luau'
$loader=Join-Path $Mods 'vicerpf_mods.dll'
$files=@($scriptPath,$loader)
if ($Acao -eq 'ativar') {$files=@($loader,$scriptPath)}
if ($Acao -ne 'status' -and (Get-Process -Name vodka,game_scarlett_master -ErrorAction SilentlyContinue)) {
    throw 'Feche o jogo antes de trocar o estado do Double Trouble.'
}
$todo=@()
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
