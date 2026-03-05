# CB2 — Windows Camera & Microphone Privacy Blocker

**System-wide hardware-level block/unblock of all cameras and mute/unmute of all microphones.**

Older project, now open-sourced. Kernel + UMDF + service architecture for maximum effectiveness.

![Windows](https://img.shields.io/badge/Windows-7%20to%2011-blue)
![License](https://img.shields.io/badge/license-MIT-green)
![Build](https://img.shields.io/badge/build-VS2022%20%2B%20WDK-red)

## ⚠️ Security & Legal Warning (read this first)

- This tool installs **kernel-mode drivers**. A bug can BSOD your machine or worse.
- Requires administrator rights and (for production use) driver signing.
- I am not responsible for any damage, lost data, or bricked systems.
- Use at your own risk. Test in a VM first.

## Features

- Toggle **all** webcams on/off at the driver level (bypasses apps)
- Toggle **all** microphones mute/unmute (including virtual devices)
- Persistent across reboots via Windows service
- Lightweight GUI + optional CLI
- Separate kernel path for cameras and UMDF/service path for mics
- No telemetry, no internet, no bloat

## How It Works

- `kernel_driver` — upper filter on the camera KS stack
- `umdf_driver` + `MicBlocker` — safer user-mode handling for audio
- `service` — privileged controller (runs as LocalSystem)
- `gui` — user interface (C++ or C#)

## System Requirements

- Windows 7 SP1 – Windows 11 24H2 (tested up to 24H2 with test signing)
- Visual Studio 2022 + Windows Driver Kit (WDK) for building
- Administrator rights for installation

## Building from Source

1. Clone the repo
2. Open `cb2.sln` (or the individual .vcxproj files) in VS2022
3. Install latest WDK
4. Build in Release x64 (and x86 if you need)
5. Drivers are in `kernel_driver` and `umdf_driver` output folders

## Installation

```batch
:: From elevated command prompt
sc create CB2Service binPath= "C:\path\to\service.exe"
sc start CB2Service
:: Then run the GUI or use the .inf files for drivers
Full instructions with screenshots will be added once I modernize the installer.
Usage
Run the GUI → big toggle buttons for Camera and Microphone
Or use CLI: cb2.exe --camera off --mic mute
Uninstallation
Run the uninstaller or manually:
batchsc stop CB2Service
sc delete CB2Service
:: Remove drivers via Device Manager or devcon
Known Limitations (2026 reality)
Requires test signing or paid EV certificate on modern Windows 11 with HVCI
Some UWP/Store apps may still see a disabled device instead of "no device"
Not compatible with Windows 11 24H2 Secure Boot + strict driver policy without attestation signing

Contributing
Pull requests welcome. Must pass Driver Verifier and CodeQL.
License
MIT — see LICENSE file.
Acknowledgments
Original code by Fotios Basagiannis.