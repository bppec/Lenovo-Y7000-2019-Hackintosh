# Lenovo 拯救者 Y7000 2019 · macOS Tahoe

个人实机归档：i5-9300HF（无核显）、GTX 1650 4 GB、Intel AC 9560，内屏 CMN15E8，HDMI 外屏 Philips PHL 271V8。测试环境：macOS 26.7.5、NullMoth 3.3。不是通用 EFI。

## 功能总览

**实测**表示已观察到实际效果；**已识别**表示设备或服务存在，不等于每项功能都通过验证；**已配置**表示 EFI 启用了对应适配。详见 [完整功能、驱动及 ACPI 清单](Features.md) 和 [隔空投送指南](AirDrop.md)。

| 功能 | 本机结果 | 范围与依赖 |
| --- | --- | --- |
| OpenCore 引导 | 实测 | Tahoe 26.7.5，图形化选择器，5 秒倒计时 |
| 独显与双屏 | 实测 | GTX 1650 内屏 eDP + 外屏 HDMI 均为 1080p；系统显示 Metal 4，依赖另装 NullMoth 3.3 |
| 内屏亮度 | 实测 | 两条 NBCI 背光表补丁，系统原生滑块调节物理背光，无需旧探测 Kext |
| 外屏亮度 | 实测 | PHL 271V8 通过 DDC/CI 调硬件；不是系统控制中心独立滑块 |
| 双屏亮度 App | 配套应用 | 菜单栏、独立或同步调节、指针所在屏幕快捷键、登录项、热插拔重扫 |
| 数字小键盘 | 实测 | 自研 NumLock 0.2.0，开机初始化和实体键切换 |
| 内置键盘、触控板 | 已识别 | PS/2 键盘映射，I²C 精确触控板已接入 Apple 多点触控服务 |
| Wi-Fi、有线网络 | 链路已激活 | Intel AC 9560、Realtek RTL8111；系统网络界面可见 |
| 蓝牙 | 已识别 | Intel 固件与 BlueTool 适配，蓝牙处于开启状态 |
| AirPods Pro 2 / A2DP 音频 | 实测 | BlueToolFixup 替换为 Fast-Connect 分支并添加 `-btlfxa2dpcheck`，修复 `Failed to read BT clock` 导致的 A2DP 无声；HFP 通话仍为 8 kHz CVSD，未优化 |
| 隔空投送 | 系统报告支持 | 已集成实验性 AWDL 与 BLE 广播；双向文件传输待确认 |
| 声卡、麦克风、HDMI/DP 音频 | 已识别 | Realtek ALC257 输入输出与 NVIDIA 数字音频端点，未逐项试听 |
| USB 与摄像头 | 已识别 | 定制 14 个逻辑端口，内置摄像头和蓝牙已枚举 |
| NVMe 与 TRIM | 已识别 | WD SN730，系统报告 TRIM 已启用 |
| 电池与电源 | 已识别 | 电池电量、充电状态、外接电源、X86PlatformPlugin |
| 硬件传感器、睡眠唤醒 | 已配置 | SMC 插件、USB 供电与睡眠补丁，非全场景验证 |
| 故障恢复 | 已配置 | OpenCore 辅助工具、重置 NVRAM、NullMoth 单次禁用和移除入口 |

## 下载与源码

| 目录 | 内容 |
| --- | --- |
| `EFI/` | V0.4.2 OpenCore 配置及组件，已脱敏 |
| `PanelLight/` | V0.5.1 双屏亮度菜单栏应用源码和图标 |
| `NumLock/` | V0.2.0 数字键盘驱动源码 |

可执行 App 和 EFI 独立压缩包见 Releases。App 本地 ad-hoc 签名，未公证。需要命令行工具可用 `cd PanelLight && bash build.sh` 自行构建；`cd NumLock && bash build.sh` 构建数字键盘驱动，不自动修改 EFI。

## 恢复注意事项

**GitHub 版不能直接作为本机完整身份备份。** `PlatformInfo → Generic` 的 MLB、ROM、SystemSerialNumber、SystemUUID 已清空或置零；蓝牙控制器信息已置零。请使用自己原有的身份信息，不要提交修改后的配置。移除了历史配置、未引用的 itlwm、旧压缩包、快捷方式和未启用的启动音频资源。系统内的 NullMoth 显卡驱动不包含在 EFI，需另行匹配。此配置沿用实机的非默认系统安全选项（包括 AMFI 和 SIP 相关配置），不建议套用到其他环境。先备份原引导并准备独立恢复途径，不要覆盖唯一可启动的 EFI。不要通过此实验性 ACPI 配置引导 Windows。

## 已验证的亮度路径

- 内屏：`ACPI → Patch` 的两条 `Y7000 NBCI GETBACKLIGHT flat` 补丁只匹配该机 11112 字节的 SSDT，保留原有 32 项数值；配合 `nvrmacpibl=1`，本机 `_DSM 0x14` 从 0 B 变为 128 B，NVKMS 注册了 `AppleBacklightDisplay`。不同固件不保证命中。
- 外屏：`nvrmfbddc=1` 开启外屏总线，显示器菜单也要打开 DDC/CI。飞利浦实测 VCP 0x10 为 100 → 45 → 100，可见亮度变化。外屏走菜单栏应用，不等同于系统控制中心原生滑块。
- 双屏亮度：默认 ⌃⌥↑/↓ 控制鼠标所在屏幕，支持同步、修改快捷键、登录自启动。复制到“应用程序”后再开启登录项。支持情况取决于显示器、线材和转接器。

## 隔空投送（AirDrop）· Intel AC 9560

EFI 已集成 [ForbiddenItlwm 0.8.0-alpha.2 Tahoe](https://github.com/retropineaple/ForbiddenItlwm/releases/tag/v0.8.0-alpha.2) 与 BTLEAdvFixup 0.9.15。本机系统报告 `AirDrop: Supported`，`awdl0` 与 `llw0` 均已出现，AWDL 共存状态为 `shared-phy-tx-rx`，故障原因为 `none`。**这些检查不代表已完成双向文件传输**，也不代表接力、随航等功能均可用。

详见 [隔空投送集成、使用与排查](AirDrop.md)，包括驱动组合、启动参数、iPhone 双向验证及升级注意事项。此功能由 EFI 提供，与双屏亮度 App 无关。

## AirPods Pro 2 蓝牙音频

Intel 蓝牙连接 AirPods Pro 2 时，macOS `bluetoothd` 的 A2DP Fast-Connect 流程会因 `Failed to read BT clock` 判定失败，表现为已连接但 48 kHz 输出无声；选 AirPods 麦克风则切到 HFP 8 kHz，可能暂时出声。

EFI 0.4.2 使用带 A2DP Fast-Connect 修复的 `BlueToolFixup` 2.7.3，并在 `boot-args` 中启用 `-btlfxa2dpcheck`。本机已确认新参数随启动生效，A2DP 输出为 48000 Hz。使用时将输出设为 AirPods Pro，输入尽量选择内置麦克风并关闭系统设置的声音窗口；若把 AirPods 作为输入，仍会切到 HFP。

- 此补丁只修复 A2DP 无声，不改善 HFP 通话质量或 SCO 稳定性。
- 不要同时加载其他 BlueToolFixup 或 IntelBTPatcher；替换文件后仍需保留原有隔空投送参数。
- 键盘扫描码调试日志已关闭（`LogScanCodes=0`）。

## 组件来源

[OpenCore](https://github.com/acidanthera/OpenCorePkg) · [NullMoth](https://github.com/nullmoth/nvidia-macos-driver) · [OpenIntelWireless](https://github.com/OpenIntelWireless) · [BlueToolFixup A2DP 修复分支](https://github.com/hexxyan/BlueToolFixup-FixA2DP)。第三方组件、图标、固件与资源的权利归各自作者，仓库仅用于个人备份。
