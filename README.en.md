# DesktopEdgeIcons

[简体中文](./README.md) · **English**

Move the pointer to the left edge of the Windows desktop to reveal your icons. Move past the last column and the icons hide again after about **0.85 seconds**.

**[Download for Windows x64](https://github.com/ldzhhxx/DesktopEdgeIcons/releases/latest/download/DesktopEdgeIcons.exe)** · [Release notes and SHA-256 checksum](https://github.com/ldzhhxx/DesktopEdgeIcons/releases/latest)

## Quick start

1. Save `DesktopEdgeIcons.exe` in a folder where you plan to keep it and double-click it. Auto-hide starts immediately.
2. Press `Win + D` to show the desktop, then move the pointer to the left edge. Open, drag, or rename files as usual.
3. Move into the empty space to the right of the last icon column. The icons will disappear after a short delay.

The tray menu is in Chinese.

| Action | Result |
| --- | --- |
| Click the monitor icon in the system tray | Toggle between always visible and auto-hide |
| Run the executable again | Toggle the display mode of the running instance |
| Right-click the tray icon and select **退出并恢复图标** | Restore the icons and exit |

## Start at sign-in

Press `Win + R`, enter `shell:startup`, and press Enter. Place a **shortcut** to the executable in that folder. Windows will launch the utility the next time you sign in. Remove the shortcut to disable automatic startup.

## How it works and compatibility

DesktopEdgeIcons controls the visibility of the desktop icon list in Windows Explorer. Your files and icon layout stay in place. Windows or your wallpaper app continues to manage the background. Tested on Windows 11 x64 with Wallpaper Engine running.

- **Trigger area.** The leftmost 12 logical pixels of the desktop work area reveal the icons. Switch to the desktop first if an app covers that edge.
- **Visible area.** Icons stay visible from the left edge to roughly 40 logical pixels beyond the rightmost column, including the gaps between columns.
- **Hide delay.** The utility checks the pointer position every 100 ms and hides the icons after 850 ms outside the area. Dragging, renaming, or using a menu postpones hiding.

## Troubleshooting

**Icons don't appear at the left edge?** Check that the utility is running in the system tray. Right-click the Windows desktop and make sure **View → Show desktop icons** is selected.

**Icons stay visible after you move away?** If the tray menu shows **启用左侧显示**, select it to resume auto-hide. If it shows **始终显示桌面图标**, auto-hide is already active. A stray icon on the far right can extend the visible area across the desktop. Move it closer to the left to narrow the area.

**How do I uninstall it?** Exit from the tray menu, remove the startup shortcut if you created one, and delete the executable.

## Build from source

Install MinGW-w64 with C++17 support on Windows x64 and add `g++.exe` to your PATH. Open PowerShell in the repository root and run the following command.

```powershell
g++.exe -std=c++17 -finput-charset=UTF-8 -O2 -Wall -Wextra -municode -mwindows -static -s "-Wl,--no-insert-timestamp" DesktopEdgeIcons.cpp -o DesktopEdgeIcons.exe -loleacc -lole32 -luuid -lshell32 -luser32 -ladvapi32
```

To adjust the trigger width, right margin, or hide delay, edit `edgeWidth`, `extraMargin`, or `hideDelay` in [DesktopEdgeIcons.cpp](./DesktopEdgeIcons.cpp), then rebuild.

## License

[MIT](./LICENSE)
