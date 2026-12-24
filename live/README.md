# Theta Live • x86_64 glibc

Build on a dedicated Void Linux glibc VM as root. Use at least 24 GiB free disk space, 4 GiB RAM and working loop mounts. The build downloads signed Void packages, Blur my Shell v80, Dash to Dock v111 and Josefin Sans (OFL). SHA-256 pins cover both extensions and the font assets. Recheck extension compatibility when the rolling repositories change.

```sh
xbps-install -Sy git bash gcc pkg-config vte3-devel gtk+3-devel curl unzip dosfstools e2fsprogs util-linux mtools
git clone https://github.com/void-linux/void-mklive /build/mk
git -C /build/mk checkout 92e580a90a5e806649f95b772650f03a598c9f35
bash /path/to/Theta/live/build /build/mk
sha256sum /build/mk/Theta.iso
```

Boot the ISO with a disposable blank virtual drive. Live uses GDM autologin and the upstream Void live account with passwordless sudo. Treat the live environment as temporary. The installer targets a whole internal disk of at least 24 GiB. It excludes mounted, USB and removable drives. It requires internet, confirmation by device name and a user password. It does not support dual boot, encryption or Secure Boot. Do not select any drive holding important data. Installation is not transactional.

GNOME uses Nautilus, Ctrl+Alt+T for Theta Terminal and Kitty as an alternative. Ctrl+Shift+C/V copies and pastes in the terminal. Ctrl+=, Ctrl+- and Ctrl+0 adjust font scale. Plasma uses SDDM and Dolphin.

Click the magnifier or press Ctrl+Shift+F to search up to 10,000 lines of terminal history. Search ignores case and treats punctuation literally. Enter moves to the next match, Shift+Enter moves back and Esc returns to the shell. Reopening search selects the last query.

Open **Theta · Dock** to choose Always or Dodge windows and Theta (36 px icons) or GNOME (48 px). The default is Always with Theta sizing. From a terminal use `theta-dock smart` or `theta-dock always Theta`. Chrome is the first GNOME favorite once installed. New GNOME profiles use compact GTK headers, Josefin Sans and Noto Sans for Cyrillic. Applications with custom decorations may ignore GTK CSS.

Open **Theta · Visual Effects** or run `theta-effects choose`. The available profiles are `full` (motion and blur), `balanced` (motion and Shell blur only), `motion` (animations without blur) and `minimal` (both off). Pass a profile name to apply it directly. Run `theta-effects status` to see the current profile. With no arguments the command still toggles between minimal and full.

The target is a clean XBPS install. The live autologin, installer and passwordless sudo are not copied. The installer enables Void nonfree, checks Intel microcode and AMD firmware and compares NVIDIA PCI IDs with the current and 580 NVIDIA driver tables. Unknown cards keep the open drivers. NVIDIA DKMS depends on current kernel compatibility. If selected, Google Chrome stable is extracted at install time from the official amd64 deb after checking the checksum in Google's HTTPS package index. It is not managed by XBPS and will need separate updates.

Run `/usr/local/share/theta/hardware --report` in Live to inspect CPU, board (system fallback), PCI and active audio/network devices. The final confirmation shows the live drivers. The target gets kernel modules, firmware, PipeWire with ALSA and PulseAudio compatibility, WirePlumber and NetworkManager. Additional packages cover Wi-Fi, sound profiles and fwupd on EFI systems exposing ESRT. No firmware is flashed. See /var/log/theta-drivers.list for hardware-specific requests. Wi-Fi credentials are not copied.

## Optional software

Chrome is preselected. Clear it to skip all extras. The same checklist applies to GNOME and Plasma. XBPS checks selected native packages before disk erasure. For a full selection allow 50 GiB and internet at first login.

* Void packages include Rust and Cargo, OpenJDK 8/17/21, Clang, GCC, LLVM, Python 3 and pip, Wine and Firefox.
* Temurin 26 is installed in /opt/temurin-26 with java26 and javac26 commands. Happ uses the x64 Linux release with a privileged happd runit service. Bring your own VPN configuration. These pinned releases need separate updates.
* First login installs Brave and Discord from Flathub, the community AyuGram Flatpak, Python 3.13 through uv and Anaconda in ~/anaconda3 according to the selections. Anaconda requires explicit acceptance. Open a new shell for PATH changes. Failed first-login items retry on login or via theta-user-apps. Check ~/.local/state/theta-apps/install.log.
* SHA-256 pins in software and user-apps must be refreshed when changing third-party releases. Failed system extras are logged as OPTIONAL_FAILED after GRUB setup.

For QA, inspect the live user's runtime directory for theta-install.log, compare the live session and the installed system, and test firmware and graphics on actual hardware before general distribution.
