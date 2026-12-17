# Marco fork

Move fullscreen windows between monitors with Marco’s existing shortcuts. Exiting fullscreen keeps the window on the destination monitor.

> **Vibecoded with ChatGPT.** The patch and unofficial Arch packages are provided as-is, without warranty. Use them at your own risk. We take no responsibility if your computer catches fire, attracts Ram Saltman, or does anything else unexpected.

## Arch Linux x86_64

- [Download marco-1.29.1-1.1-x86_64.pkg.tar.zst](https://github.com/woox2k/marco/raw/refs/heads/persistent-window-settings/packaging/arch/marco-1.29.1-1.1-x86_64.pkg.tar.zst)
- [PKGBUILD and patches](https://github.com/woox2k/marco/tree/persistent-window-settings/packaging/arch)

Install the downloaded package with:

```sh
sudo pacman -U ./marco-1.29.1-1.1-x86_64.pkg.tar.zst
```

To build it yourself, check out `persistent-window-settings` and run `makepkg -si` from `packaging/arch`.

Package SHA-256: `e51be3d3149807c2d9898299c55cd5f65aa24eaf73b86de46a54440775396bc4`

[Patch branch](https://github.com/woox2k/marco/tree/persistent-window-settings) · [Upstream project](https://github.com/mate-desktop/marco)

## Window Settings

The build includes persistent window settings and the fullscreen-monitor fix.

Focus a window and open **Alt+Space → Window Settings**. You can remember its size, position and monitor, or workspace, make it open maximized, or hide Marco’s title bar and borders. **Always on Visible Workspace** is still in the main window menu. **Forget Saved Settings** clears the selected profile. **Open Config Folder** opens the directory containing `window-rules.ini` in your default file manager.

- **Match By → App Window Identity:** Use this when titles change with the active document, tab, or conversation. Marco matches both parts of `WM_CLASS`, the window role if supplied, and the window type.
- **Match By → Exact Window Title:** Use this when windows share the same app identity but have distinct, stable titles and need separate settings. An exact-title profile takes precedence over the generic profile when the window opens.
- **Apply To → First Matching Window:** Use this when you want a profile for your main window and want additional matching windows to open with their usual settings.
- **Apply To → All Matching Windows:** Use this when every matching window should inherit the same profile, even if a loading window opens before the main one.

### Save Current Size and Placement

Turning on **Remember Size**, **Remember Position and Monitor**, or **Remember Workspace** still saves the current value for that setting immediately. For **First Matching Window**, Marco also updates the enabled values when that window closes.

For **All Matching Windows**, Marco keeps the saved values when a window closes. This prevents a splash screen or secondary window from replacing the main window’s geometry. If you later move, resize, or change the workspace of the window you want as the template, choose **Save Current Size and Placement** on that window. It takes a fresh snapshot of the enabled size, position and monitor, and workspace settings. It doesn’t turn on any of those options or rearrange other open windows. You can also use it to save immediately in **First Matching Window** mode.

Profiles are stored in `$XDG_CONFIG_HOME/marco/window-rules.ini` (usually `~/.config/marco/window-rules.ini`).

[Report a bug or share feedback](https://github.com/woox2k/marco/issues)
