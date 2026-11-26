<div align="center">

<img src="data/claudeboot.svg" width="96" alt="claudeboot icon">

# claudeboot

**Windows Task Manager's "Last BIOS time" for Linux, with a full boot history.**

![Version](https://img.shields.io/badge/version-1.0-4cc2ff)
![Qt](https://img.shields.io/badge/Qt-6.5%2B-41cd52)
![Platform](https://img.shields.io/badge/platform-Linux%20%7C%20systemd-555)
![License](https://img.shields.io/badge/license-MIT-blue)

<img src="docs/screenshot.png" width="760" alt="claudeboot window showing Last BIOS time, boot breakdown and history">

<sub>Screenshot with sample data.</sub>

</div>

## Features

- **Last BIOS time** read from the ACPI firmware table, the same source Windows uses
- **Operating system and kernel**: distribution name from `os-release` and the full kernel release
- **System tab**: processor, graphics, memory, storage, motherboard, BIOS and desktop,
  read without root and without any serial numbers
- **Live up time** in Task Manager's `d:hh:mm:ss` format
- **Boot breakdown**: firmware, boot loader, kernel, initrd, userspace
- **History** of up to 1000 boots with a BIOS time chart
- **System service** that records every boot, then exits (nothing stays running)
- **Locked down**: no capabilities, no network, read-only filesystem apart from its own data
- Follows the desktop's light or dark color scheme

## Requirements

- Linux with systemd (Arch, CachyOS, Debian, Ubuntu, KDE neon, Fedora and others).
  Distributions without systemd, such as Devuan, are not supported.
- Qt 6.5 or newer (base and declarative)
- CMake 3.21+ and a C++20 compiler

| Distribution | Packages |
| --- | --- |
| Arch, CachyOS | `sudo pacman -S cmake gcc qt6-base qt6-declarative` |
| Fedora | `sudo dnf install cmake gcc-c++ qt6-qtbase-devel qt6-qtdeclarative-devel` |
| Debian, Ubuntu | `sudo apt install cmake g++ qt6-base-dev qt6-declarative-dev` plus the QtQuick QML module packages |

Developed and tested on CachyOS with Qt 6.12 and systemd 262. The other rows are
untested.

## Install

From the project folder:

```bash
./install.sh
```

It builds as your user, then uses `sudo` to install into `/usr/local` and enable
the service. The current boot is recorded immediately. Open **claudeboot** from
your application menu, or run `claudeboot`.

To remove it (history is kept):

```bash
./uninstall.sh
```

## How it works

```
 firmware ─┐
 systemd  ─┴─►  claudebootd  ──►  /var/lib/claudeboot/history.json  ──►  claudeboot
 (D-Bus)        (system service)                                         (Qt 6 / QML)
```

`claudebootd` starts during boot without delaying it, waits until systemd reports
that startup has finished, writes one entry for this boot ID, and exits.

## What the numbers mean

| Value | Meaning |
| --- | --- |
| Last BIOS time | Time in firmware before the boot loader starts (FPDT `bootloader_launch_ns`). Falls back to systemd's firmware timestamp. |
| Boot loader | Includes any time spent waiting in the boot menu. |
| Kernel, Initrd, Userspace | Same arithmetic as `systemd-analyze`. |
| Total boot time | Firmware through to startup finished. |
| Up time | Time since the kernel started, including suspend. |

Windows rounds and samples the firmware table in its own way, so on a dual boot
machine expect close, not necessarily identical, figures. Windows with Fast Startup
also keeps its up time counting across shutdowns; Linux does not.

On legacy BIOS systems, or firmware without the table, BIOS time shows as
"Not available".

## Troubleshooting

```bash
systemctl status claudebootd.service
```

```bash
journalctl -u claudebootd.service
```

A finished service shows as `inactive (dead)` with a "Recorded boot" log line.
That is expected.

## Development

```bash
cmake -S . -B build
```

```bash
cmake --build build
```

```bash
ctest --test-dir build
```

Try it without installing:

```bash
./build/claudebootd --output /tmp/history.json && ./build/claudeboot --history /tmp/history.json
```

| Path | Contents |
| --- | --- |
| `src/bootrecord.*` | Timing collection and history file, shared by both programs |
| `src/daemon.cpp` | Recorder service |
| `src/backend.*`, `src/gui.cpp` | Viewer backend |
| `src/sysinfo.*` | System specs for the System tab |
| `qml/` | Interface |
| `data/` | Service unit, desktop entry, icon |
| `tests/` | Unit tests |

## License

[MIT](LICENSE)
