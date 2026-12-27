# Theta Live

Theta boots into GNOME on Wayland and offers a choice of GNOME or KDE Plasma during installation. It is built on Void Linux for x86_64 glibc.

![Theta wallpaper](../live/theta.svg)

**Experimental installer.** Try a blank virtual disk with 40 GiB first. Installation requires internet. Whole disk erases all partitions. Existing partition formats the selected Linux partition and adds EFI files. Free space creates new partitions without shrinking filesystems. Back up the entire drive. Live has passwordless sudo.

[Download](https://github.com/warwakei/theta/releases) · [Handbook](https://thetalinux.fun/docs/en/) · [Руководство](https://thetalinux.fun/docs/ru/)

## Desktop

GNOME includes Nautilus and Theta Terminal, a C++ terminal built with VTE. Press Ctrl+Alt+T to open it. Theta Visual Effects lets you keep the animations while limiting blur to GNOME Shell. Plasma uses Dolphin and SDDM.

## Development

- [Build and test the ISO](../live/README.md)
- [Inspect hardware selection](../live/hardware)
- [Review disk eligibility and installation](../live/backend)

Run `bash live/tests/check` from the repository root. The tests use simulated PCI devices and local driver tables. No disk, network or root access is required.
