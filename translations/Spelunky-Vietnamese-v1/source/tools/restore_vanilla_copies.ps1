# Recreate the *.VANILLA copies the installer made (real_end.ps1 removed them by mistake). Source: game-backup\spelunky\vi_real\Data (vanilla).
$G = 'E:\GOGGalaxy\Spelunky'; $bk = 'E:\002.Github\043.ReverseEngine\game-backup\spelunky\vi_real\Data'
foreach ($r in 'Localization\italian.pct', 'Textures\alltex.wad', 'Textures\alltex.wad.wix', 'Textures\fontmain.fnt', 'Textures\fonthud.fnt', 'Textures\fontkid.fnt') {
    $dst = $G + '\Data\' + $r + '.VANILLA'
    if (-not (Test-Path -LiteralPath $dst)) { Copy-Item -LiteralPath ($bk + '\' + $r) -Destination $dst; Write-Output ('restored ' + $r + '.VANILLA') } else { Write-Output ('present ' + $r + '.VANILLA') }
}
Test-Path ($G + '\Spelunky.exe.VANILLA')
