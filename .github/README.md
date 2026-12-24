# Theta Live

Theta boots into GNOME on Wayland and offers a choice of GNOME or KDE Plasma during installation. It is built on Void Linux for x86_64 glibc.

![Theta wallpaper](../live/theta.svg)

**Experimental full-disk installer.** Use a disposable VM with a new virtual disk of at least 24 GiB. Installation requires internet and erases the entire selected disk. The live session has passwordless sudo.

## Desktop

GNOME includes Nautilus and Theta Terminal, a C++ terminal built with VTE. Press Ctrl+Alt+T to open it. Theta Visual Effects lets you keep the animations while limiting blur to GNOME Shell. Plasma uses Dolphin and SDDM.

## Development

- [Build and test the ISO](../live/README.md)
- [Inspect hardware selection](../live/hardware)
- [Review disk eligibility and installation](../live/backend)

Run `bash live/tests/check` from the repository root. The tests use simulated PCI devices and local driver tables. No disk, network or root access is required.
