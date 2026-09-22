# SV Malé Display-Projekt 1.0.0

Zielhardware: Waveshare ESP32-S3-Touch-LCD-7B, Touch, 1024×600.

## Installation
1. ZIP entpacken, z. B. nach `C:\SV_Male_Display`.
2. PowerShell im Projektordner öffnen.
3. Ausführen: `powershell -ExecutionPolicy Bypass -File .\install_into_waveshare.ps1 -WaveshareRoot "C:\Pfad\ESP32-S3-Touch-LCD-7B-master"`
4. Projektordner in VS Code öffnen.
5. In PlatformIO **Build** starten.
6. Display über USB-to-UART-Type-C anschließen, COM-Port wählen und **Upload** starten.

## Status
Das Projekt enthält die vollständige Anwendungsstruktur und übernimmt die offiziellen Waveshare-Treiber aus deiner lokalen Repository-Kopie. Es wurde hier statisch geprüft, aber nicht gegen die ESP32-S3-Zieltoolchain kompiliert und nicht auf echter Hardware getestet.
