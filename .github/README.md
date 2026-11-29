# Marco fork

Move fullscreen windows between monitors with Marco’s existing shortcuts. Exiting fullscreen keeps the window on the destination monitor.

> **Vibecoded with ChatGPT.** The patch and unofficial Arch packages are provided as-is, without warranty. Use them at your own risk. We take no responsibility if your computer catches fire, attracts Ram Saltman, or does anything else unexpected.

## Arch Linux x86_64

- [Download marco-1.29.0-2.1-x86_64.pkg.tar.zst](https://github.com/woox2k/marco/raw/refs/heads/fullscreen-monitor-move/packaging/arch/marco-1.29.0-2.1-x86_64.pkg.tar.zst)
- [PKGBUILD and patches](https://github.com/woox2k/marco/tree/fullscreen-monitor-move/packaging/arch)

Install the downloaded package with:

```sh
sudo pacman -U ./marco-1.29.0-2.1-x86_64.pkg.tar.zst
```

To build it yourself, check out `fullscreen-monitor-move` and run `makepkg -si` from `packaging/arch`.

Package SHA-256: `c934a2c489790c94ca53897a10386dfb03816eff3fa3a1582c305e2550922dc4`

[Patch branch](https://github.com/woox2k/marco/tree/fullscreen-monitor-move) · [Upstream project](https://github.com/mate-desktop/marco)
