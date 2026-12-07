$ErrorActionPreference = 'Continue'
$Raiz = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
Set-Location $Raiz
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
$OutputEncoding = New-Object System.Text.UTF8Encoding $false
$script:Problemas = 0

function Write-Ok([string]$Texto)   { Write-Host "✓ $Texto" -ForegroundColor Green }
function Write-Mal([string]$Texto)  { Write-Host "✕ $Texto" -ForegroundColor Red; $script:Problemas++ }
function Write-Aviso([string]$Texto){ Write-Host "! $Texto" -ForegroundColor Yellow }
function Write-Info([string]$Texto) { Write-Host "  → $Texto" }

function Get-EnvValor([string]$Clave, [string]$PorDefecto = '') {
  $archivo = Join-Path $Raiz '.env'
  if (-not (Test-Path -LiteralPath $archivo)) { return $PorDefecto }
  $valor = $null
  foreach ($linea in Get-Content -LiteralPath $archivo -Encoding UTF8) {
    $linea = $linea.TrimStart([char]0xFEFF)
    if ($linea -match ('^\s*' + [regex]::Escape($Clave) + '\s*=(.*)$')) { $valor = $Matches[1] }
  }
  if ($null -eq $valor) { return $PorDefecto }
  $valor = $valor.Trim()
  if ($valor -match '^"([^"]*)"') { $valor = $Matches[1] }
  elseif ($valor -match "^'([^']*)'") { $valor = $Matches[1] }
  else { $valor = ($valor -replace '\s+#.*$', '').Trim() }
  if ($valor -eq '') { return $PorDefecto }
  return $valor
}

function Test-Docker {
  docker info *> $null
  return ($LASTEXITCODE -eq 0)
}

function Get-EstadoContenedor([string]$Nombre) {
  $estado = docker inspect -f '{{.State.Status}}' $Nombre 2>$null
  if ($LASTEXITCODE -ne 0) { return '' }
  return "$estado".Trim()
}

function Invoke-MariaDB([string]$Sql, [string]$Usuario, [string]$Clave, [string]$Base, [switch]$Tabla) {
  $argumentos = @('exec', '-i', '-e', "MYSQL_PWD=$Clave", 'calidad-agua-db', 'mariadb', '-u', $Usuario)
  if ($Tabla) { $argumentos += '--table' } else { $argumentos += '-N' }
  if ($Base) { $argumentos += $Base }
  $Sql | docker @argumentos
}

function Get-IpLocal {
  $conf = Get-NetIPConfiguration -ErrorAction SilentlyContinue |
    Where-Object { $_.IPv4DefaultGateway -ne $null -and $_.NetAdapter.Status -eq 'Up' } |
    Select-Object -First 1
  if ($conf) { return $conf.IPv4Address[0].IPAddress }
  return ''
}
