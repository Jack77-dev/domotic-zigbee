# deploy.ps1 — Déploiement du sketch zigbee-interface sur l'ESP32-C6
# 1) ferme tout moniteur série ouvert (libère le port COM)
# 2) compile + téléverse : arduino-cli compile --upload
# 3) rouvre le moniteur série à 115200 bauds
# Usage depuis la racine du projet : .\deploy.ps1
# Carte et port COM définis dans zigbee-interface\sketch.yaml (default_fqbn / default_port).

$ErrorActionPreference = 'Stop'
$sketch = 'zigbee-interface'

# 1. Fermer les moniteurs série (arduino-cli monitor, PuTTY, Tera Term...) pour libérer le port COM
Get-Process -ErrorAction SilentlyContinue |
    Where-Object { $_.ProcessName -match '^(arduino-cli|putty|teraterm)$' } |
    Stop-Process -Force -ErrorAction SilentlyContinue

# 2. Compiler et téléverser le sketch (port COM lu depuis sketch.yaml ; directives Zigbee ZCZR depuis ci.json)
arduino-cli compile --fqbn esp32:esp32:esp32c6:PartitionScheme=zigbee_zczr,ZigbeeMode=zczr --upload $sketch
if ($LASTEXITCODE -ne 0) {
    Write-Warning "Echec compile/upload (code $LASTEXITCODE). Si blocage sur 'Connecting...' : appuyer sur le bouton BOOT de la carte (max 2 essais)."
    exit $LASTEXITCODE
}

# 3. Ouvrir le moniteur série (port repris depuis sketch.yaml si renseigné) et vérifier les messages de boot
$monitorArgs = @('--config', 'baudrate=115200')
if (Test-Path "$sketch\sketch.yaml") {
    $m = Select-String -Path "$sketch\sketch.yaml" -Pattern 'default_port:\s*(\S+)' | Select-Object -First 1
    if ($m -and $m.Matches[0].Groups[1].Value) { $monitorArgs += @('--port', $m.Matches[0].Groups[1].Value) }
}
arduino-cli monitor @monitorArgs
