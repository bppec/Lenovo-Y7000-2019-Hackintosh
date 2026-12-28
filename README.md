# Lenovo 拯救者 Y7000 2019 · macOS Tahoe

个人实机归档：i5-9300HF（无核显）、GTX 1650 4 GB、Intel AC 9560，内屏 CMN15E8，HDMI 外屏 Philips PHL 271V8。测试环境：macOS 26.7.5、NullMoth 3.3。不是通用 EFI。

| 目录 | 内容 |
| --- | --- |
| `EFI/` | V0.4.1 OpenCore 配置及组件，已脱敏 |
| `PanelLight/` | V0.5.1 双屏亮度菜单栏应用源码和图标 |
| `NumLock/` | V0.2.0 数字键盘驱动源码 |

可执行 App 和 EFI 独立压缩包见 Releases。App 本地 ad-hoc 签名，未公证。需要命令行工具可用 `cd PanelLight && bash build.sh` 自行构建；`cd NumLock && bash build.sh` 构建数字键盘驱动，不自动修改 EFI。

## 恢复注意事项

**GitHub 版不能直接作为本机完整身份备份。** `PlatformInfo → Generic` 的 MLB、ROM、SystemSerialNumber、SystemUUID 已清空或置零；蓝牙控制器信息已置零。请使用自己原有的身份信息，不要提交修改后的配置。移除了历史配置、未引用的 itlwm、旧压缩包、快捷方式和未启用的启动音频资源。系统内的 NullMoth 显卡驱动不包含在 EFI，需另行匹配。此配置沿用实机的非默认系统安全选项（包括 AMFI 和 SIP 相关配置），不建议套用到其他环境。先备份原引导并准备独立恢复途径，不要覆盖唯一可启动的 EFI。不要通过此实验性 ACPI 配置引导 Windows。

## 已验证的亮度路径

- 内屏：`ACPI → Patch` 的两条 `Y7000 NBCI GETBACKLIGHT flat` 补丁只匹配该机 11112 字节的 SSDT，保留原有 32 项数值；配合 `nvrmacpibl=1`，本机 `_DSM 0x14` 从 0 B 变为 128 B，NVKMS 注册了 `AppleBacklightDisplay`。不同固件不保证命中。
- 外屏：`nvrmfbddc=1` 开启外屏总线，显示器菜单也要打开 DDC/CI。飞利浦实测 VCP 0x10 为 100 → 45 → 100，可见亮度变化。外屏走菜单栏应用，不等同于系统控制中心原生滑块。
- 双屏亮度：默认 ⌃⌥↑/↓ 控制鼠标所在屏幕，支持同步、修改快捷键、登录自启动。复制到“应用程序”后再开启登录项。支持情况取决于显示器、线材和转接器。

## 组件来源

[OpenCore](https://github.com/acidanthera/OpenCorePkg) · [NullMoth](https://github.com/nullmoth/nvidia-macos-driver) · [OpenIntelWireless](https://github.com/OpenIntelWireless) 。第三方组件、图标、固件与资源的权利归各自作者，仓库仅用于个人备份。
