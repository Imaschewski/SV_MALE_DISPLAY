param([Parameter(Mandatory=$true)][string]$WaveshareRoot)
$demo=Join-Path $WaveshareRoot 'examples\Arduino\examples\16_LVGL_V9_DEMO'
if(!(Test-Path $demo)){throw "Waveshare-Demoordner nicht gefunden: $demo"}
$vendor=@('gt911.cpp','gt911.h','i2c.cpp','i2c.h','io_extension.cpp','io_extension.h','lvgl_port.cpp','lvgl_port.h','rgb_lcd_port.cpp','rgb_lcd_port.h','touch.cpp','touch.h')
foreach($f in $vendor){Copy-Item (Join-Path $demo $f) (Join-Path $PSScriptRoot 'src') -Force}
Write-Host 'Waveshare-Treiber wurden nach src kopiert.' -ForegroundColor Green
Write-Host 'Oeffne jetzt diesen Ordner in VS Code und starte PlatformIO Build.'
