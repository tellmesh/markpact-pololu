$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
Set-Location $Root
$Bin = if ($env:BIN) { $env:BIN } else { ".\dist\uritic-host-windows-amd64.exe" }
$WebDir = if ($env:WEB_DIR) { $env:WEB_DIR } else { ".\src\web" }
$MqttBroker = if ($env:MQTT_BROKER) { $env:MQTT_BROKER } else { "tcp://127.0.0.1:1883" }
$MqttBase = if ($env:MQTT_BASE) { $env:MQTT_BASE } else { "uritic/tic-t249" }
& $Bin --listen ":8791" --web-dir $WebDir --mqtt-broker $MqttBroker --mqtt-base $MqttBase
