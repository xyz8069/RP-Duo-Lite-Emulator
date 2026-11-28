# RP Duo Lite Emulator

RP Duo Lite Emulator 是基于 Android Emulator 的非官方定制构建，为 RP Duo Lite 双屏外壳和游戏手柄输入提供独立的模拟器实现。它与 Android Studio 自带的 Emulator 分开安装。

> 本项目与 Google、Android 或 RP Duo Lite 厂商无关。"RP Duo Lite" 名称归其权利人所有，此处仅用于描述适配目标。当前预编译构建面向 Apple Silicon Mac（macOS arm64），属于实验性软件。

English documentation: [README.en.md](README.en.md)

## 仓库与 Release 的关系

- **普通用户**不需要碰源码：直接从 [GitHub Releases](../../releases) 下载 macOS arm64 预编译包，按[安装与启动](#安装与启动)操作即可。
- **本仓库**是完整的 AOSP `external/qemu` 源码树（上游分支 emu-master-dev，Emulator 基线版本 35.6.3 Canary，基线 merge commit `ae9d18d2`），在其上叠加了本项目的修改（约 28 个文件，集中在 `android-qemu2-glue/` 与 `android/` 目录）。
- 为减小体积，上游 QEMU roms 等与本构建无关的 git 子模块已被移除（见提交 `a5c955ab`）。

## 图片

<p align="center">
  <img width="480" alt="RP Duo Lite 双屏设备皮肤预览" src="docs/images/device-overview.png"><br>
  <sub>皮肤静态总览：上屏开口为占位色（见已知限制），非副屏黑屏</sub>
</p>

<p align="center">
  <img width="360" alt="皮肤控制区布局" src="docs/images/controller-layout.png"><br>
  <sub>控制区布局：左十字键与摇杆、右 ABXY 与摇杆，均为皮肤上的可点击区域</sub>
</p>

<p align="center">
  <img width="640" alt="Android 主屏实际运行截图" src="docs/images/android-main-display.png"><br>
  <sub>RP Duo Lite AVD 上捕获的 Android 主屏运行画面</sub>
</p>

第三张是在 RP Duo Lite AVD 上捕获的 Android 主屏运行画面。Android 的虚拟副屏不能通过当前 Emulator 的 screencap 接口单独截取，因此皮肤总览图中的屏幕开口显示为占位色，不代表副屏黑屏。

## 功能

- 把 1920 x 1080 主屏和 1280 x 960 副屏嵌入设备皮肤。
- 用鼠标点击 ABXY、十字键、L1/L2、R1/R2；拖动左右摇杆发送模拟轴输入，松开后回中。
- 在 macOS 上通过 HID 读取兼容的 USB 或蓝牙手柄，并转发按钮、方向帽和摇杆输入。
- 向 Android 暴露独立的 VirtIO 游戏手柄输入设备（`rp-duo-gamepad-pci`）。
- 在副屏绘制后恢复主屏 OpenGL 上下文，避免主屏渲染受到副屏绘制影响。

## 兼容性

- 主机：macOS Apple Silicon（arm64）
- 系统镜像：Android 15 / API 35，arm64-v8a
- AVD 名称：RP_duo_lite
- Android SDK：需安装 Emulator、Platform-Tools 和 API 35 arm64 系统镜像
- GPU：默认使用 macOS Host GPU
- 源码基线：AOSP Android Emulator emu-master-dev 分支（35.6.3 Canary）
- 当前未验证 Intel Mac、Linux 或 Windows

## 皮肤

皮肤已包含在仓库的 [skins/RP-Duo-Lite-Plus-Skin](skins/RP-Duo-Lite-Plus-Skin) 目录中。SVG 是可编辑的设备图源（`device.svg`），PNG 是 Emulator 实际加载的皮肤背景。目录名保留了历史命名中的 "Plus" 字样，与文档中的 "RP Duo Lite" 指同一设备外观。

## 安装与启动

1. 安装 Android Studio 和 Android SDK，并下载 Android 15 / API 35 的 arm64 系统镜像。
2. 在 Device Manager 中创建名为 RP_duo_lite 的 API 35 arm64 AVD。
3. 将下面配置加入 AVD 的 config.ini，并把 skin.path 改为皮肤目录的绝对路径（`RP-Duo-Lite-Emulator` 为示例目录名，即你克隆本仓库后的目录名）：

```ini
hw.lcd.width=1920
hw.lcd.height=1080
hw.lcd.density=400
hw.display1.width=1280
hw.display1.height=960
hw.display1.density=381
hw.display1.xOffset=581
hw.display1.yOffset=1631
hw.display1.flag=1739
hw.multi_display_window=yes
skin.dynamic=yes
skin.path=/absolute/path/to/RP-Duo-Lite-Emulator/skins/RP-Duo-Lite-Plus-Skin
```

> 皮肤自带的 [hardware.ini](skins/RP-Duo-Lite-Plus-Skin/hardware.ini) 只提供一组保守默认值；AVD config.ini 中的同名配置会覆盖它。以本节的 config.ini 数值为准。

4. 使用 GitHub Release 中的 macOS arm64 发行包，保持 Emulator 目录内的库和资源文件原样。然后运行启动脚本（仓库内位于 [launcher/Launch RP Duo Lite Emulator.command](launcher/Launch%20RP%20Duo%20Lite%20Emulator.command)，Release 包中位于 `RP Duo Lite Emulator/` 顶层目录）：

```sh
"./RP Duo Lite Emulator/Launch RP Duo Lite Emulator.command" -avd RP_duo_lite -no-snapshot
```

启动脚本按顺序读取 ANDROID_SDK_ROOT、ANDROID_HOME，最后尝试 macOS 默认 SDK 路径 ~/Library/Android/sdk。也可以在 Android Studio External Tools 中添加该启动脚本，并传入 -avd RP_duo_lite。

### 环境变量

| 变量 | 作用 | 默认值 |
| --- | --- | --- |
| `RP_DUO_LITE_GPU` | 覆盖 GPU 模式（如 `swiftshader_indirect`） | `host` |
| `RP_DUO_LITE_GAMEPAD` | 设为任意非空值时，向 Guest 暴露 VirtIO 游戏手柄设备 | 脚本内置开启 |
| `ANDROID_SDK_ROOT` / `ANDROID_HOME` | Android SDK 路径，脚本按此顺序探测 | `~/Library/Android/sdk` |

脚本另会导出 `ANDROID_EMULATOR_FEATURES=-Vulkan`，用于固定 Emulator 的图形后端特性开关。

## 游戏手柄输入

鼠标操作皮肤上的控制图形：按键在按下期间高亮，摇杆在拖动时显示偏移并在松开后回中。物理手柄由 macOS HID 输入转发到 Android 的虚拟手柄设备。

不同手柄的 HID 按键编号和轴范围可能不同，具体映射可能需要按设备调整。游戏还需自行支持 Android Gamepad 输入。当前已在 Android 侧确认虚拟设备以 GAMEPAD / JOYSTICK 类型注册；建议连接目标手柄完成一次端到端验证。

## 已知限制

- 副屏内容无法通过 `adb screencap` 或 Emulator 截屏接口单独捕获，文档图中的副屏开口为占位色。
- HID 手柄映射未经全设备覆盖测试，个别手柄可能需要调整按键/轴映射后重新编译。
- 仅验证过 Apple Silicon Mac；Intel Mac、Linux、Windows 需要自行移植物理手柄输入桥接（当前使用 macOS IOKit HID）。
- 预编译包基于特定 Emulator 基线，升级上游分支后需要重新验证。

## Troubleshooting

- **启动脚本报 "Set ANDROID_SDK_ROOT"**：未找到 SDK。显式 `export ANDROID_SDK_ROOT=$HOME/Library/Android/sdk` 后重试。
- **副屏不出现**：确认 AVD config.ini 中 `hw.display1.*` 与 `hw.multi_display_window=yes` 均已写入，且系统镜像是 API 35 arm64；多显示器支持依赖系统镜像。
- **画面异常或性能差**：尝试 `RP_DUO_LITE_GPU=swiftshader_indirect`（软件渲染）或 `RP_DUO_LITE_GPU=angle_indirect` 后再启动。
- **使用其他 AVD**：`-avd <名称>` 传入即可；分辨率与副屏配置需与目标 AVD 的 config.ini 匹配。

## 从源码构建

源码构建需要完整的 AOSP Emulator 多仓库开发环境。请先参考 [Android Emulator macOS 构建说明](android/docs/DARWIN-DEV.md) 安装 Xcode 和依赖，并把本仓库放在完整源码树的 external/qemu 目录。

在仓库目录构建：

```sh
android/rebuild.sh
```

配置完成后，可以用 Ninja 做增量构建：

```sh
ninja -C objs-direct emulator
```

本项目的实体游戏手柄接入使用 macOS IOKit HID；其他宿主平台需要单独实现物理手柄输入桥接。

## GitHub Release

每次发布提供单独的 macOS arm64 压缩包，包含：

- 完整 Emulator 运行时（emulator、qemu、lib64、resources 等目录原样保留）
- 启动脚本（`RP Duo Lite Emulator/Launch RP Duo Lite Emulator.command`）
- `skins/RP-Duo-Lite-Plus-Skin`
- `LICENSE`、`NOTICE.txt`、`NOTICE.csv`（三者均已提交在仓库根目录）

不要只打包 emulator 或 qemu-system-aarch64，因为它们依赖同目录的动态库、插件和资源。

发布前请在一台干净的 Apple Silicon Mac 上验证：

- 启动脚本能定位 Android SDK 和 API 35 arm64 系统镜像。
- AVD 冷启动完成，Android 显示管理器中存在主副屏。
- 鼠标 ABXY、十字键、肩键和摇杆映射可用。
- 至少一款实际连接的 HID 手柄完成按键和摇杆验证。
- 发行包保留所有上游许可证及 NOTICE 文件。

## 参与贡献

欢迎通过 Issue 反馈兼容性结果（手柄型号 + macOS 版本 + 表现），或提交针对 HID 映射、多显示器行为的修复。由于源码树很大，提交 PR 前请先在 Issue 中说明改动范围。

## Roadmap

- HID 手柄映射配置化（无需重编译即可适配不同手柄）。
- Intel Mac 及 Linux 平台的输入桥接实现。
- 副屏内容捕获方案研究。

## 上游与许可

本项目基于 [AOSP platform/external/qemu](https://android.googlesource.com/platform/external/qemu/)，并包含 Android Emulator 及 QEMU 的上游代码和依赖。各组件适用不同许可证：

- 上游代码：Android Emulator 部分为 Apache License 2.0，QEMU 部分为 GPLv2（见根目录 [LICENSE](LICENSE)、[NOTICE](NOTICE) 与 [LICENSES/](LICENSES) 目录）。
- 本项目新增/修改的代码（VirtIO 游戏手柄设备、macOS HID 转发、皮肤、启动脚本）同样以 Apache License 2.0 提供。
- 预编译运行时的第三方组件清单见 [NOTICE.txt](NOTICE.txt) 与 [NOTICE.csv](NOTICE.csv)。发布源码或二进制时请一并保留相应 LICENSE 与 NOTICE 文件。

- [Android Emulator 文档](https://developer.android.com/studio/run/emulator)
- [macOS Emulator 构建指南](android/docs/DARWIN-DEV.md)
