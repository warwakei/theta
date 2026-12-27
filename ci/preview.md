This x86_64 GNOME Live preview includes the signed Theta 0.1.0 updater. Install GNOME and open **Settings → System → Theta Software Update → Check for Updates**. Daily checks are enabled by default. Installation requires confirmation and administrator privileges. No connector is needed on new installations. Updates are disabled in Live sessions and unavailable on Plasma.

QEMU testing covered Live boot and a separate GNOME guest prepared with the image’s setup script. The guest used an older version marker to exercise the signed update. Full disk installation and physical hardware remain unverified.

Download the ISO directly and check the ISO against SHA256SUMS.txt. The desktop and kernel are based on preview 31e78140. Use a disposable VM first. Installation requires internet. Back up the entire drive before changing partitions. Secure Boot and encryption are unsupported.

[English guide](https://thetalinux.fun/docs/en/) · [Руководство](https://thetalinux.fun/docs/ru/)
