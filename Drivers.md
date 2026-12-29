# EFI 0.4.2 驱动注入清单

依照 `Kernel → Add` 原顺序，仅列启用项，含插件与 USB 映射。版本取自 `CFBundleVersion`，不等同于上游标签。`25.x` 表示 Darwin 25（macOS Tahoe），未限定不代表其他系统经过验证。

| 序号 | Kext 或插件 | 版本 | 内核范围 |
|---:|---|---|---|
| 1 | `Lilu.kext` | 1.7.3 | 未限定 |
| 2 | `RestrictEvents.kext` | 1.1.7 | 未限定 |
| 3 | `NVMeFix.kext` | 1.1.4 | 18.0.0 ～ 不限 |
| 4 | `NMTrust.kext` | 1.0.0 | 25.0.0 ～ 25.99.99 |
| 5 | `VirtualSMC.kext` | 1.3.9 | 未限定 |
| 6 | `AMFIPass.kext` | 1.4.1 | 未限定 |
| 7 | `AppleALC.kext` | 1.9.9 | 未限定 |
| 8 | `SimpleHDA.kext` | 1.0.0 | 未限定 |
| 9 | `IntelBluetoothFirmware.kext` | 2.5.4 | 未限定 |
| 10 | `BlueToolFixup.kext` | 2.7.3 | 未限定 |
| 11 | `BTLEAdvFixup.kext` | 0.9.15 | 25.0.0 ～ 25.99.99 |
| 12 | `RealtekRTL8111.kext` | 2.4.2 | 未限定 |
| 13 | `ForbiddenItlwm.kext` | 0.8.0 | 25.0.0 ～ 25.99.99 |
| 14 | `SMCBatteryManager.kext` | 1.2.9 | 未限定 |
| 15 | `SMCProcessor.kext` | 1.3.9 | 未限定 |
| 16 | `SMCSuperIO.kext` | 1.3.9 | 未限定 |
| 17 | `NMHDA.kext` | 1.0.0 | 未限定 |
| 18 | `USBToolBox.kext` | 1.2.0 | 未限定 |
| 19 | `UTBMap.kext` | 1.1 | 未限定 |
| 20 | `VoodooI2C.kext/Contents/PlugIns/VoodooInput.kext` | 1.1.7 | 未限定 |
| 21 | `VoodooI2C.kext/Contents/PlugIns/VoodooGPIO.kext` | 1.1 | 未限定 |
| 22 | `VoodooI2C.kext/Contents/PlugIns/VoodooI2CServices.kext` | 1 | 未限定 |
| 23 | `VoodooI2C.kext` | 2.9.1 | 未限定 |
| 24 | `VoodooI2CHID.kext` | 1 | 未限定 |
| 25 | `VoodooPS2Controller.kext` | 2.2.8 | 未限定 |
| 26 | `VoodooPS2Controller.kext/Contents/PlugIns/VoodooPS2Keyboard.kext` | 2.2.8 | 未限定 |
| 27 | `VoodooPS2Controller.kext/Contents/PlugIns/VoodooPS2Mouse.kext` | 2.2.8 | 未限定 |
| 28 | `VoodooPS2Controller.kext/Contents/PlugIns/VoodooPS2Trackpad.kext` | 2.2.8 | 未限定 |
| 29 | `Y7000NumLock.kext` | 0.2.0 | 25.0.0 ～ 25.99.99 |

说明：第 10 项 `BlueToolFixup.kext` 已替换为 hexxyan 的 2.7.3 Fast-Connect A2DP 分支，需配合 `-btlfxa2dpcheck` 使用；第 26 项键盘插件中 `LogScanCodes=0`，其余映射保持不变。

## 未注入的附带组件

这些文件存在于目录中，但不在启用清单内：BrightnessKeys.kext、IntelMausi.kext、NMKbdBacklight.kext、SMCLightSensor.kext、UTBDefault.kext、WhateverGreen.kext、XHCI-unsupported.kext、YogaSMC.kext。不要据此认定相关功能已开启。

返回 [功能与限制](Features.md) · [隔空投送](AirDrop.md) · [首页](README.md)
