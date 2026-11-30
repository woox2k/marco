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

## Window Settings in the 2.4 test build

The download above is the fullscreen-monitor build (2.1). The Window Settings feature is in the separately distributed 2.4 test build.

Focus a window and open **Alt+Space → Window Settings**. You can remember its size, position and monitor, or workspace, make it open maximized, or hide Marco’s title bar and borders. **Always on Visible Workspace** is still in the main window menu. **Forget Saved Settings** clears the selected profile.

- **Steam and Friends List:** On each window, choose **Match By → Exact Window Title** before setting up the profile. Marco matches the app’s X11 identity plus the exact title. An exact-title profile takes precedence over the generic profile when the window opens.
- **Discord:** Use **Match By → App Window Identity** and **Apply To → All Matching Windows**. The app identity consists of both parts of `WM_CLASS`, the window role if supplied, and the window type. Changing channels does not change the selected profile.

### Save Current Size and Placement

Turning on **Remember Size**, **Remember Position and Monitor**, or **Remember Workspace** still saves the current value for that setting immediately. For **First Matching Window**, Marco also updates the enabled values when that window closes.

For **All Matching Windows**, Marco keeps the saved values when a window closes. This prevents a splash screen or secondary window from replacing the main window’s geometry. If you later move, resize, or change the workspace of the window you want as the template, choose **Save Current Size and Placement** on that window. It takes a fresh snapshot of the enabled size, position and monitor, and workspace settings. It doesn’t turn on any of those options or rearrange other open windows. You can also use it to save immediately in **First Matching Window** mode.

Profiles are stored in `$XDG_CONFIG_HOME/marco/window-rules.ini` (usually `~/.config/marco/window-rules.ini`).
