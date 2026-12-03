param(
    [string]$GamePath = '',
    [switch]$Quiet
)
& (Join-Path (Split-Path -Parent $MyInvocation.MyCommand.Path) 'uninstall.ps1') -GamePath $GamePath -Quiet:$Quiet
