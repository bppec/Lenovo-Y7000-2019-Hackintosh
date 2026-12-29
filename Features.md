# Y7000 2019 功能与驱动清单

对象是 EFI 0.4.2 + macOS Tahoe 26.7.5 (25G450) + 系统侧 NullMoth 3.3 + 可选双屏亮度 0.5.1。机型标识 MacBookPro16,2。以下按 `EFI/OC/config.plist` 中实际启用的项目整理，不把仅在目录中出现的文件当成驱动已启用。

## 显卡与显示

- i5-9300HF 无核显。NVIDIA GeForce GTX 1650 4 GB 独显直连。系统侧已加载 NVRM、NVAccel、NVRMFB 和 NVRMAGDC 3.3。系统报告 Metal 4，双屏正常显示，不据此承诺全部 Metal 特性、硬件编解码、DRM 或游戏兼容性。**单独安装本 EFI 不会安装 NVIDIA 驱动。**
- 群创 CMN15E8 / N156HCE-EN1 内屏：1920×1080，`AppleBacklightDisplay`，原生背光参数 0…65535。两条 `Y7000 NBCI GETBACKLIGHT flat` 补丁作用于 LENOVO CB-01 SSDT 的 0203 和 0200 两个条件分支，保留 32 个原始整数，改成平铺包。实机日志显示 `NBCI _DSM 0x14` 返回 128 字节，首字 `0x8001a450`，随后 NVKMS 成功注册背光。不是依赖 PNLF、EC 试调或 Gamma 遮罩。未单独验证所有 Fn 组合键。
- 飞利浦 PHL 271V8：HDMI 1920×1080。`nvrmfbddc=1` 使外屏发布一个 I²C 接口，通过 VCP 0x10 调节，实测 100→45→100。其他显示器必须支持并开启 DDC/CI，扩展坞、转接线可能阻断通信。未验证所有 DP/USB-C 输出。
- `NMTrust` 1.0.0 是 NullMoth 配套信任组件，`NMHDA` 1.0.0 配合系统侧数字音频驱动。EFI 禁用 `com.apple.iokit.IONDRVSupport`，为本机 NVIDIA 方案的兼容配置，不可照搬到其他显卡。

## 双屏亮度 App（可选，不属于 EFI 驱动）

菜单栏太阳图标；内屏使用 IODisplay 原生参数、外屏使用 DDC/CI。独立滑块 5%～100%，同步模式设置相同逻辑百分比，并不保证视觉亮度一致。默认 Control+Option+↑/↓ 每次 5 个百分点，按鼠标所在屏幕选择，重名同型号时建议用独立滑块。设置中可录制快捷键、恢复默认、选择登录启动。登录项由 SMAppService 管理，可能需要系统批准。插拔和唤醒后重新检测，不自动写回旧亮度；不拦截 Fn、不替换控制中心。两屏实机读取成功；并非每项 UI 行为都已人工验证。

## 网络、蓝牙及隔空投送

- `RealtekRTL8111` 2.4.2：有线以太网 en0 链路已激活，本次协商 100Base-TX 全双工；不代表测速或千兆验证结果。
- `ForbiddenItlwm` 0.8.0-alpha.2：Intel AC 9560，系统 Wi-Fi 接口 en1 活动。`IntelBluetoothFirmware` 2.5.4、`BlueToolFixup` 2.7.3（Fast-Connect A2DP 分支）、`BTLEAdvFixup` 0.9.15：蓝牙固件、蓝牙兼容、AirPods A2DP 时钟修复和低功耗广播适配。系统显示蓝牙开启。不要同时启用旧 AirportItlwm、itlwm 或 IntelBTPatcher。
- `awdl0`、`llw0` 与系统 AirDrop 支持状态已确认。参阅 [AirDrop 集成说明](AirDrop.md)。未确认双向传文件、接力、随航、通用控制、Apple Watch 解锁或通用剪贴板。

### AirPods Pro 2 / A2DP 音频

- 原问题：Intel 蓝牙下 AirPods Pro 2 连接成功但 48 kHz 输出无声，`bluetoothd` 在 A2DP Fast-Connect 阶段记录 `Failed to read BT clock`；打开声音输入页或选择 AirPods 麦克风会切到 HFP/SCO 8 kHz，可能暂时有声，关闭后 A2DP 又无声。
- 修复：将标准 `BlueToolFixup` 2.7.3 替换为 [hexxyan/BlueToolFixup-FixA2DP](https://github.com/hexxyan/BlueToolFixup-FixA2DP) 2.7.3，并在 `boot-args` 追加 `-btlfxa2dpcheck`。补丁仅在启用该参数时工作，绕过 `bluetoothd` 中依赖 HCI Read Clock 结果的分支。Bundle ID 和显示版本仍为 `as.acidanthera.BlueToolFixup` 2.7.3。
- 实测状态：本机已确认 `-btlfxa2dpcheck` 随启动生效，系统报告 AirPods Pro 输出为 48000 Hz A2DP。使用建议：输出选 AirPods Pro，输入优先选内置麦克风并关闭声音设置窗口；若切换 AirPods 麦克风，仍会进入 HFP。
- 边界：HFP 仍回退 8 kHz CVSD，日志可见 SCO 未知句柄与缓冲断言，通话和麦克风稳定性未优化；补丁是否兼容未来 macOS 更新未知。`-btleadv` 等隔空投送参数保持独立，不要同时加载另一份 BlueToolFixup 或 IntelBTPatcher。

## 键盘、触控板和 USB

- `VoodooPS2Controller` 2.2.8 及 Keyboard / Mouse / Trackpad 三个 2.2.8 插件，负责 PS/2 输入兼容；实际触控板走 I²C。键盘配置保留左 Ctrl 与 Win 互换、自定义扫描码和 ADB 映射，修正小键盘 4、5、6、* 被识别为媒体键的问题。V0.4.2 已将 `LogScanCodes` 关闭为 `0`，不再输出逐键扫描码调试日志，NumLock 映射保持不变。
- 自研 `Y7000NumLock` 0.2.0：为内置 USB HID 048D:C100、位置 0x14800000 的 NumLock 指示灯初始化和切换提供支持，实机 `NumLockMode=toggle`。配合键盘驱动实现小键盘使用；更改 USB 映射可能导致不匹配。
- `VoodooInput` 1.1.7、`VoodooGPIO` 1.1、`VoodooI2CServices` 1、`VoodooI2C` 2.9.1、`VoodooI2CHID` 1：I²C HID、GPIO 和多指输入，配置 `-vi2c-force-polling`。TPD0 已连接 PrecisionTouchpad、VoodooI2CNativeEngine 与 AppleMultitouchTrackpadHIDEventDriver。未逐项验证手势。
- `USBToolBox` 1.2.0 和 `UTBMap` 1.1：定制 HS01～09、SS01～05 共 14 个逻辑端口，并非 14 个物理接口；XhciPortLimit 关闭。USB 树可见 Integrated Camera、Bluetooth USB Host Controller 和 USB Hub，摄像头画质、各端口速度及睡眠供电须实测。

## 音频、存储与电源

- `AppleALC` 1.9.9、`SimpleHDA` 1.0.0：系统识别 Realtek ALC257 模拟输出与耳机端点、双声道输入及 Right Analog Mic；默认输入输出均为 ALC257。`NMHDA` 与另装 `NMXAudio` 关联 NVIDIA HDMI/DP 音频。能列出端点不等于扬声器、插孔切换、录音降噪或多声道都测试通过。
- `NVMeFix` 1.1.4：NVMe 兼容与电源管理；本机 WDC PC SN730 已识别且 TRIM 为 Yes。未对其他 SSD、长睡眠或读写性能作保证。
- `VirtualSMC` 1.3.9 提供 SMC 模拟；`SMCBatteryManager` 1.2.9 提供电池和电源报告，实机 AppleSmartBattery 和 pmset 可读。`SMCProcessor`、`SMCSuperIO` 均为 1.3.9，用于传感器支持，不保证每个温度、风扇转速均可读，不提供已验证的风扇调速功能。`X86PlatformPlugin` 已活动。
- `Lilu` 1.7.3 提供补丁框架，`RestrictEvents` 1.1.7 用于系统兼容，`AMFIPass` 1.4.1 为兼容性组件。保留原机 SIP、AMFI 和启动安全相关设置，并非苹果默认安全状态。键盘扫描码调试日志已关闭（`LogScanCodes=0`）。

## 引导、ACPI 与恢复

- OpenCanopy 图形菜单，Etho/Nordic 主题，5 秒倒计时，隐藏辅助项，启用键盘输入，未启用 UEFI 鼠标及音频。`apfs_aligned.efi`、`HfsPlus.efi`、`OpenRuntime.efi`、`OpenCanopy.efi`、`ResetNvramEntry.efi` 分别用于文件系统、运行时、图形引导和 NVRAM 恢复。重置 NVRAM 不是例行步骤。
- `NullMothSafe.efi` 配置两项：Start once without NVIDIA driver（单次无驱动启动）和 Remove NVIDIA driver（移除驱动）。没有实测恢复流程，勿将移除当成临时禁用。
- 10 张启用的 SSDT：AWAC（时钟兼容）、EC（嵌入式控制器适配）、GPRW（唤醒事件）、I2C（触控板总线）、PMCR（电源管理适配）、PNLF（保留的显示设备定义，非本机成功调光的依据）、PS2K（键盘配置）、PTSWAK（睡眠/唤醒钩子）、USBX（USB 供电）、XCPM（CPU 电源管理）。配合 GPRW→XPRW、_PTS→ZPTS、_WAK→ZWAK 及上述两条 NBCI 补丁。合盖、长睡眠、唤醒后的 HDMI/USB/Wi-Fi 恢复未做完整验证。

完整注入顺序见 [驱动清单](Drivers.md)。本机使用的外置系统组件、macOS 软件与 EFI 分开维护，未打包系统目录、个人驱动日志或设备身份数据。
