[CmdletBinding()]
param(
    [string]$GamePath = '',
    [switch]$Force,
    [switch]$Quiet
)
& (Join-Path (Split-Path -Parent $MyInvocation.MyCommand.Path) 'install.ps1') @PSBoundParameters
