# deploy.ps1 — Déploiement du sketch zigbee-interface sur l'ESP32-C6
# 1) ferme tout moniteur série ouvert (libère le port COM)
# 2) compile + téléverse : arduino-cli compile --upload
# 3) rouvre le moniteur série à 115200 bauds
# Usage depuis la racine du projet : .\deploy.ps1
# Carte et port COM définis dans zigbee-interface\sketch.yaml (default_fqbn / default_port).

$ErrorActionPreference = 'Stop'
$sketch = 'zigbee-interface'

# fqbn et port COM lus depuis sketch.yaml (source de vérité)
$fqbn = $null
$port = $null
if (Test-Path "$sketch\sketch.yaml") {
    $mFqbn = Select-String -Path "$sketch\sketch.yaml" -Pattern 'default_fqbn:\s*(\S+)' | Select-Object -First 1
    if ($mFqbn) { $fqbn = $mFqbn.Matches[0].Groups[1].Value }
    $mPort = Select-String -Path "$sketch\sketch.yaml" -Pattern 'default_port:\s*(\S+)' | Select-Object -First 1
    if ($mPort) { $port = $mPort.Matches[0].Groups[1].Value }
}

# 1. Fermer les moniteurs série (arduino-cli monitor, PuTTY, Tera Term...) pour libérer le port COM
Get-Process -ErrorAction SilentlyContinue |
    Where-Object { $_.ProcessName -match '^(arduino-cli|putty|teraterm)$' } |
    Stop-Process -Force -ErrorAction SilentlyContinue

# 2. Compiler et téléverser le sketch (fqbn complet depuis sketch.yaml : Zigbee ZCZR + CDCOnBoot)
$compileArgs = @('compile', '--upload', $sketch)
if ($fqbn) { $compileArgs = @('compile', '--fqbn', $fqbn, '--upload', $sketch) }
arduino-cli @compileArgs
if ($LASTEXITCODE -ne 0) {
    Write-Warning "Echec compile/upload (code $LASTEXITCODE). Si blocage sur 'Connecting...' : appuyer sur le bouton BOOT de la carte (max 2 essais)."
    exit $LASTEXITCODE
}

# 3. Ouvrir le moniteur série (port repris depuis sketch.yaml) et vérifier les messages de boot
$monitorArgs = @('--config', 'baudrate=115200')
if ($port) { $monitorArgs += @('--port', $port) }
arduino-cli monitor @monitorArgs
