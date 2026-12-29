# 隔空投送（AirDrop）集成说明

适用本机 Y7000 2019、Intel Wireless-AC 9560、macOS Tahoe 26.7.5（25G450）。使用系统 Finder 隔空投送，不是 LocalSend，也不依赖双屏亮度 App。该无线方案为实验性 alpha 版本，不能据此保证其他机型、不同系统版本或全部连续互通功能。

## EFI 已包含的配置

| `Kernel → Add` | 版本 | 用途 |
| --- | --- | --- |
| IntelBluetoothFirmware.kext | 2.5.4 | Intel 蓝牙固件 |
| BlueToolFixup.kext | 2.7.3（Fast-Connect A2DP 分支） | 蓝牙兼容性 + AirPods A2DP 时钟修复 |
| BTLEAdvFixup.kext | 0.9.15 Tahoe | 蓝牙低功耗广播适配 |
| ForbiddenItlwm.kext | 0.8.0-alpha.2 Tahoe（加载版本显示 0.8.0） | Intel Wi-Fi / AWDL |

`NVRAM → Add → 7C436110-AB2A-4BBB-A880-FE41995C9F82 → boot-args` 已包含：

```text
-btleadv -itlawdliwm -itlawdliwmtx -itlawdliwmawsync
```

用本版无需重复添加。不要用这四项覆盖原有参数；不要同时加载 AirportItlwm、itlwm 等其他同卡驱动，也不要将 IntelBTPatcher 与 BTLEAdvFixup 同时加载。蓝牙正常工作还依赖正确的 USB 端口映射。无线配置以本仓库 `EFI/OC/config.plist` 为准，而不是早期 AirportItlwm 版本的说明。

EFI 0.4.2 的完整 `boot-args` 还包含 `-btlfxa2dpcheck`，用于 AirPods Pro 2 的 A2DP 无声修复，与隔空投送互不替代，应一起保留。`BlueToolFixup` 已替换为带该补丁的分支版本，不要再单独替换成标准版。

## 使用与实测

1. Mac 和 iPhone 都开启 Wi-Fi 与蓝牙，靠近并解锁，关闭个人热点。Mac 打开 Finder → 前往 → 隔空投送。
2. 需要排除通讯录匹配问题时，Mac 临时允许“所有人”发现，iPhone 选择“所有人，限 10 分钟”。
3. 从 iPhone 分享一张图片到 Mac，确认下载完成并能打开。再从 Mac 发送小文件到 iPhone，确认对方实际收到。测试完恢复原接收权限。
4. 当前已核实：四个驱动均已加载；系统显示 `AirDrop: Supported`；有 `awdl0`、`llw0`；`ITLAWDLCoexStage=shared-phy-tx-rx`、`ITLAWDLCoexFaultReason=none`。**尚无双向收发实测记录**。可发现不等于可传输。

## 只读排查

```sh
kmutil showloaded | grep -iE 'ForbiddenItlwm|BTLEAdvFixup|IntelBluetoothFirmware|BlueToolFixup|IntelBTPatcher|AirportItlwm'
system_profiler SPAirPortDataType | grep -iE 'AirDrop|隔空投送|awdl0'
ifconfig -l
ioreg -l -w0 | grep -E '"ITLAWDLCoex(Stage|Channel|FaultReason)" ='
```

若看不到对方，先检查蓝牙、发现权限、热点和驱动冲突。AC 9560 本配置使用共享无线信道，发现或传输不稳可对比当地允许的 5 GHz 主信道 44 或 149。切勿公开完整网络诊断、序列号、蓝牙地址或个人 EFI。

## 更新和回退

更新 macOS 前，确认上游明确支持目标版本；保留独立可恢复引导。按所用版本说明在升级前切换至兼容的稳定无线配置并核对 `-btleadv` 已移除。出现问题优先恢复原配置和对应参数，不要为此清空整机 NVRAM。GitHub 的 EFI 已脱敏，恢复前需要补齐自己的机器身份。

上游：[ForbiddenItlwm v0.8.0-alpha.2](https://github.com/retropineaple/ForbiddenItlwm/releases/tag/v0.8.0-alpha.2) · [IntelBluetoothFirmware](https://github.com/OpenIntelWireless/IntelBluetoothFirmware) · [BrcmPatchRAM / BlueToolFixup](https://github.com/acidanthera/BrcmPatchRAM) · [A2DP 修复分支](https://github.com/hexxyan/BlueToolFixup-FixA2DP) · [Apple AirDrop 使用说明](https://support.apple.com/zh-cn/119857)。
