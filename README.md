# DesktopEdgeIcons

鼠标贴近桌面左边缘，Windows 原生图标就会出现。移出图标区域约 **0.85 秒**后，图标自动收起，桌面又只剩壁纸。

**[下载 Windows x64 版](https://github.com/ldzhhxx/DesktopEdgeIcons/releases/latest/download/DesktopEdgeIcons.exe)** · [版本与校验文件](https://github.com/ldzhhxx/DesktopEdgeIcons/releases/latest) · [English](#english)

## 使用

1. 把 `DesktopEdgeIcons.exe` 放在想长期保留的目录，双击运行。自动隐藏默认开启。
2. 按 `Win + D` 回到桌面，把鼠标移到最左边。指针停在各列图标之间时，图标会保持可见。
3. 单击系统托盘里的小电脑图标，切换常显和自动隐藏。右键选择「退出并恢复图标」即可退出。

想要登录时自动启动，按 `Win + R`，输入 `shell:startup`，把程序的**快捷方式**放进打开的文件夹。要取消自启，移除这个快捷方式即可。

## 工作方式

程序只控制资源管理器桌面图标列表的可见性。文件位置、图标排列和壁纸都由 Windows 或壁纸软件管理。在 Windows 11 x64 上与 Wallpaper Engine 同时运行过。

- 触发区是桌面工作区左侧约 12 个逻辑像素。其他应用遮住左边缘时，先切回桌面。
- 保持显示的范围从左边缘延伸到最右一列图标外约 40 个逻辑像素。把图标靠左排列，可以让鼠标更快离开这片区域。
- 每 100 毫秒检查一次指针位置。拖动、重命名或操作菜单时会推迟隐藏。
- 如果贴边没有反应，先在 Windows 桌面右键菜单的「查看」里确认「显示桌面图标」已勾选。

## English

Move the pointer to the left edge of the Windows desktop to reveal the original icons. Move beyond the last icon column and they hide again after about **850 ms**.

[Download the portable x64 executable](https://github.com/ldzhhxx/DesktopEdgeIcons/releases/latest/download/DesktopEdgeIcons.exe) and run it. Press `Win + D` to reveal the desktop first if an app covers its left edge. Keep **View → Show desktop icons** enabled in Windows.

Click the monitor icon in the notification area to pause or resume. The tray menu is in Chinese. Choose the last item to exit and restore the icons. To run at sign-in, put a shortcut to the executable in `shell:startup`.

Tested on Windows 11 x64 alongside Wallpaper Engine. The utility shows and hides Explorer’s icon list and leaves file locations, icon positions, and wallpaper management to Windows.

## 编译 / Build

Windows x64 · MinGW-w64 · C++17 · PowerShell

```powershell
g++.exe -std=c++17 -finput-charset=UTF-8 -O2 -Wall -Wextra -municode -mwindows -static -s "-Wl,--no-insert-timestamp" DesktopEdgeIcons.cpp -o DesktopEdgeIcons.exe -loleacc -lole32 -luuid -lshell32 -luser32 -ladvapi32
```

源码中的 `edgeWidth`、`extraMargin` 和 `hideDelay` 分别控制触发宽度、右侧余量和收起延迟。修改后重新编译即可。

## License

[MIT](LICENSE)
