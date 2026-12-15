# DesktopEdgeIcons

**简体中文** · [English](./README.en.md)

**靠左显示桌面图标，触底显示任务栏。** 移出图标区域约 **0.85 秒**后，桌面图标自动收起。任务栏的显示和收起时间由 Windows 控制。

**[下载 Windows x64 便携版](https://github.com/ldzhhxx/DesktopEdgeIcons/releases/latest/download/DesktopEdgeIcons.exe)** · [版本说明与 SHA-256 校验文件](https://github.com/ldzhhxx/DesktopEdgeIcons/releases/latest)

## 快速上手

1. 将 `DesktopEdgeIcons.exe` 保存到固定目录，双击运行。桌面图标自动隐藏默认开启。
2. 按 `Win + D` 回到桌面，把鼠标移到屏幕最左边。移到图标上即可正常打开、拖动或重命名文件。
3. 将鼠标移到最后一列图标右侧的空白处。稍等片刻，图标就会收起。
4. 要让底部任务栏也自动隐藏，右键单击系统托盘里的小电脑图标，勾选「自动隐藏任务栏（Windows 设置）」。把鼠标移到屏幕底部即可唤出任务栏。

| 操作 | 效果 |
| --- | --- |
| 单击托盘图标或再次运行程序 | 切换桌面图标的常显和自动隐藏模式 |
| 右键托盘图标，勾选或取消「自动隐藏任务栏（Windows 设置）」 | 开启或关闭 Windows 任务栏自动隐藏 |
| 右键托盘图标，选择「退出并恢复图标」 | 恢复桌面图标显示并退出程序 |

任务栏开关直接读写 Windows 的系统设置。程序启动时沿用当前设置，每次打开菜单时刷新勾选状态。退出程序后，Windows 继续使用你最后选择的任务栏设置。

从 v1.0.0 升级时，先右键托盘图标退出旧版，再用新版替换原来的 EXE 并运行。

## 登录时启动

按 `Win + R`，输入 `shell:startup`，回车。将程序的**快捷方式**放进打开的文件夹，下次登录 Windows 时就会自动运行。移除快捷方式即可取消自启。

## 工作方式与兼容性

程序通过 Windows 资源管理器控制桌面图标列表的可见性。文件位置和图标排列保持原样，壁纸仍由 Windows 或壁纸软件管理。已在 Windows 11 x64 上与 Wallpaper Engine 同时运行过。

- **触发范围**为桌面工作区最左侧约 12 个逻辑像素。其他应用覆盖屏幕左边缘时，先切回桌面。
- **保持显示的范围**从左侧延伸至最右一列图标外约 40 个逻辑像素。鼠标经过两列图标之间的空隙时，图标仍会显示。
- **收起延迟**为 850 毫秒。程序每 100 毫秒检查一次鼠标位置，拖动、重命名或操作菜单时会推迟收起。

## 常见问题

**靠左时没有出现图标？** 检查程序是否在系统托盘中运行，并确认 Windows 桌面右键菜单的「查看 → 显示桌面图标」已勾选。

**鼠标移开了，图标还在？** 如果托盘菜单显示「启用左侧显示」，点击该项恢复自动隐藏。如果显示「始终显示桌面图标」，说明自动隐藏已开启。若桌面右侧散落着图标，可将它们移到靠左的位置，缩小保持显示的范围。

**想让任务栏始终显示？** 在托盘菜单中取消勾选「自动隐藏任务栏（Windows 设置）」。也可以在 Windows 11 的「设置 → 个性化 → 任务栏 → 任务栏行为」里关闭自动隐藏。

**如何卸载？** 从托盘菜单退出程序，删除之前添加的启动快捷方式，再删除可执行文件。

## 从源码编译

在 Windows x64 上安装支持 C++17 的 MinGW-w64，将 `g++.exe` 加入 PATH。在项目根目录打开 PowerShell，运行以下命令。

```powershell
g++.exe -std=c++17 -finput-charset=UTF-8 -O2 -Wall -Wextra -municode -mwindows -static -s "-Wl,--no-insert-timestamp" DesktopEdgeIcons.cpp -o DesktopEdgeIcons.exe -loleacc -lole32 -luuid -lshell32 -luser32 -ladvapi32
```

要调整触发宽度、右侧余量或收起延迟，修改 [DesktopEdgeIcons.cpp](./DesktopEdgeIcons.cpp) 中的 `edgeWidth`、`extraMargin` 或 `hideDelay`，然后重新编译。

## 许可证

[MIT](./LICENSE)
