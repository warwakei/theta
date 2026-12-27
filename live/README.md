# Theta Live • x86_64 glibc

Build on a dedicated Void Linux glibc VM as root. Use at least 24 GiB free disk space, 4 GiB RAM and working loop mounts. The build downloads signed Void packages, Blur my Shell v80, Dash to Dock v111 and Josefin Sans (OFL). SHA-256 pins cover both extensions and the font assets. Recheck extension compatibility when the rolling repositories change.

```sh
xbps-install -Sy git bash gcc pkg-config vte3-devel gtk+3-devel curl unzip dosfstools e2fsprogs util-linux mtools
xbps-install -y patch meson ninja gcc pkg-config glib-devel gsettings-desktop-schemas-devel gettext gtk-update-icon-cache setxkbmap wayland-devel ModemManager-devel accountsservice-devel alsa-plugins colord-gtk-devel gnome-bluetooth-devel gnome-desktop-devel gnome-menus-devel gnome-online-accounts-devel gnome-settings-daemon-devel grilo-devel ibus-devel libSM-devel libgtop-devel libpwquality-devel mit-krb5-devel libnma-devel polkit-devel pulseaudio-devel samba-devel upower-devel vala-devel libxml2-devel libX11-devel gtk4-devel libadwaita-devel cups-devel libgudev-devel libwacom-devel clutter-devel libsecret-devel libcanberra-devel udisks2-devel gsound-devel gcr4-devel gnutls-devel tecla
git clone https://github.com/void-linux/void-mklive /build/mk
git -C /build/mk checkout 92e580a90a5e806649f95b772650f03a598c9f35
bash /path/to/Theta/live/build /build/mk
sha256sum /build/mk/Theta.iso
```

Boot the ISO with a disposable blank virtual drive. Live uses GDM autologin and the upstream Void live account with passwordless sudo. Treat the live environment as temporary. Choose **Free space** to allocate a new ext4 root from a specific contiguous unallocated range. The size field uses whole GiB (minimum 24). The installer reserves an extra 600 MiB for a separate EFI partition on UEFI, or 602 MiB for EFI and BIOS boot partitions on a blank BIOS disk. On BIOS the MBR is written. Existing partition tables require GPT and UEFI for this option. No filesystem is shrunk. The new partition is selected automatically and created only after CREATE confirmation and repository checks. The installer can also erase an entire internal disk or format an existing Linux filesystem partition (24 GiB minimum). Reusing an existing partition requires UEFI, GPT and exactly one FAT EFI system partition on the same drive. It adds EFI/Theta and a firmware boot entry. Existing EFI/Theta directories block the operation. Back up the entire drive first. It excludes mounted, USB and removable drives. It requires internet, confirmation by device name and a user password. It does not configure other operating systems in GRUB, encryption or Secure Boot. The wizard shows stage progress and keeps diagnostics in $XDG_RUNTIME_DIR/theta-install.log. Do not select any drive holding important data. Installation is not transactional.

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

## System updates and live networking

build-settings pins GNOME Control Center 48.3 and adds the Theta dialog to System. Build with the matching Void GNOME stack. The local binary and D-Bus service take precedence over the distribution copy. Rebuild them for each GNOME upgrade. The upstream GPL source URL and checksum are in build-settings. The changes are in theta-panel.inc and build-settings.


Live uses kernel modalias matching plus a one-shot runit fallback for unbound PCI and USB network interfaces. NetworkManager handles DHCP and Wi-Fi. Test an offline session with nmcli device and inspect /run/theta-network.log.

## Signed GNOME updates

The installed GNOME session checks the latest stable GitHub Release after 90 seconds and then daily. Settings → System → Theta Software Update also works when scheduled checks are disabled. The release channel contains version and version.sig. After confirmation and administrator authentication the installer fetches theta.tar.gz and its detached signature from the matching theta-vX.Y.Z tag. It verifies the pinned public key, version and fixed destination list. A failed file replacement attempts rollback. Power loss may still require recovery. Administrators can inspect the installed version in /etc/theta/version.

The 31e78140 ISO predates the channel. Follow the [one-time setup](https://thetalinux.fun/docs/en/#updates) on the installed GNOME desktop. Live sessions and Plasma do not use this updater. When current, manual checks offer an interactive XBPS update separately. Firmware, boot partitions and personal files are outside the Theta bundle.

### Publishing

Keep the signing key outside Git, build hosts and CI. Back it up encrypted offline. Check that the release public key matches live/release.pem. Bump live/version using three decimal components, review the payload in live/pack-update, run bash live/tests/check on Linux and commit. From the repository root on the signing machine run:

    bash live/pack-update /path/to/empty/output /absolute/private/key.pem

Create a draft GitHub Release for theta-vX.Y.Z at the reviewed commit. Attach version, version.sig, theta.tar.gz, theta.tar.gz.sig and connect-theta.sh. Verify the assets and publish as latest. Never replace published tags. Keep ISO-only releases marked as prereleases so they cannot displace the update channel. For a corrective release use a higher version. Test the previous client against the new package before publishing.
