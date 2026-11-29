# muuefi-odin

| 项目 | 内容 |
| --- | --- |
| 设备 | Xiaomi Mi MIX 4 (`odin`) |
| SoC | SM8350-AC / Snapdragon 888+ |
| 固件框架 | Mu-Silicium / EDK II，AArch64 |
| 平台 GUID | `186335EA-CEB0-4FBC-9604-FE6EDFC62C67` |
| 默认显示 | `SimpleFbDxe`，1080×2400×32 |
| FD 布局 | `0x9FD00000`，`0x200000` 字节 |
| 主要用途 | Windows on ARM 引导与板级硬件初始化 |
| 发布范围 | 本仓源码与板级描述；不包含厂商固件、镜像、私钥或设备备份 |

## 当前状态

| 检查 | 状态 | 证据等级 |
| --- | --- | --- |
| EDK II DEBUG 构建 | 已生成 2 MiB `SILICIUM_UEFI.fd` | 构建产物 |
| Windows 11 ARM64 启动 | 已启动到 Windows | 用户实测 |
| 触摸 | 已驱动 | 用户实测 |
| USB | 修复中；固件已包含 host 切换与 VBUS 初始化 | 源码状态，非本仓独立实测 |
| 本仓变更实机刷写 | 未执行 | 本次整理未访问设备 |
| 一键复现 | 否；仍需完整 Mu 树与自有 `Binaries/odin` | 外部依赖 |

## 活跃组件

| 组件 | 状态 | 说明 |
| --- | --- | --- |
| `odin/AcpiTables.inf` | 默认启用 | 使用本仓 DSDT 与 Silicium-ACPI 的 SM8350 表 |
| `odin-windows/AcpiTables.inf` | 可选 | 完整 SM8350 Windows 表集；`USE_WINDOWS_ACPI=1`，仍需应用板级差异 |
| `OdinKeyInputDxe` | 启用 | SPMI 电源键/音量键映射为 Enter/Up/Down，并写重启原因 |
| `OdinTouchInitDxe` | 启用 | GENI SE11、FocalTech、时钟/复位/供电初始化；随后切换 DWC3 到 host |
| `SimpleFbDxe` | 默认启用 | `USE_CUSTOM_DISPLAY_DRIVER = 0` |
| Qualcomm vendor DXE | 启用 | 来自设备自身 `xbl_a`，不随仓发布 |
| `OdinUsbHostDxe` | 未启用 | 实验驱动，不在 DSC/APRIORI/DXE 中 |
| `OdinBootMemoryDxe` | 未启用 | 实验内存发布驱动，不在默认固件中 |
| `OdinBringupLog` | 未启用 | 诊断驱动，不在默认固件中；启用后会自动复位 |

## 源码结构

| 路径 | 内容 |
| --- | --- |
| `Platforms/Xiaomi/odinPkg/odin.dsc` | 平台定义与活跃组件 |
| `Platforms/Xiaomi/odinPkg/odin.fdf` | FD/FV 布局 |
| `Platforms/Xiaomi/odinPkg/Include/` | APRIORI、DXE 与 raw 文件清单 |
| `Platforms/Xiaomi/odinPkg/Drivers/OdinTouchInitDxe/` | 触摸、GENI SPI、时钟与板级常量 |
| `Platforms/Xiaomi/odinPkg/Drivers/OdinKeyInputDxe/` | SPMI 按键输入 |
| `Platforms/Xiaomi/odinPkg/Library/` | MemoryMap 与 ConfigurationMap |
| `ACPI/Platforms/Xiaomi/odin/` | 默认 DSDT 源码、编译表与 manifest |
| `ACPI/Platforms/Xiaomi/odin-windows/` | 可选 Windows 完整表集与板级差异清单 |
| `BootShim/`、`Resources/` | boot image 组装输入 |
| `OPERATIONS.md` | 本次整理与发布记录 |

## 构建

| 步骤 | 要求 |
| --- | --- |
| 放置板级包 | 将 `Platforms/Xiaomi/odinPkg` 放入完整 Mu-Silicium 检出的 `Platforms/Xiaomi/odinPkg` |
| 放置 ACPI | 将两个 `ACPI/Platforms/Xiaomi/odin*` 目录覆盖到 `Silicium-ACPI/Platforms/Xiaomi/` |
| 放置组装输入 | 将 `BootShim` 与 `Resources` 放到 Mu 树约定位置 |
| 生成厂商输入 | 从自有设备 `xbl_a` 提取 `Binaries/odin`，不得入库 |
| 工具链 | CLANGPDB、AArch64、Mu/Basecore 与 Qualcomm/Silicium 子模块 |
| 构建参数 | `ENABLE_SECUREBOOT=0`、`FD_BASE=0x9fd00000`、`FD_SIZE=0x200000`、`FD_BLOCKS=0x200`、`DEVICE_MODEL=0` |
| 输出 | `Build/odinPkg/DEBUG_CLANGPDB/FV/SILICIUM_UEFI.fd` |

## 板级事实

| 项目 | 值 | 来源 |
| --- | --- | --- |
| DRAM 基址 | `0x80000000` | odin 设备树与 `xbl_a` 内存表 |
| UEFI FD | `0x9FD00000 / 0x200000` | SEC 链接地址与内存图 |
| 面板 | 1080×2400 | odin 面板设备树与卷内 Panel_K8 描述 |
| 显示保留区 | `0xEA600000 / 0x2400000` | 本板内存图采用较宽的保留范围 |
| 触摸总线 | GENI SE11，`0x00A8C000 / 0x4000` | odin 设备树 |
| USB 控制器 | DWC3，`0x0A600000` | odin 设备树 |
| UFS 主机 | `0x01D84000` | odin 设备树 |
| SMBIOS retail SKU | `2106118C` | 参考设备型号字段 |

## 风险与边界

| 项目 | 说明 |
| --- | --- |
| 直接硬件访问 | 触摸/按键驱动直接操作 MMIO、GPIO、时钟、复位与 PMIC |
| USB 行为 | `OdinTouchInitDxe` 会切换 DWC3 模式并在 ReadyToBoot 阶段请求 VBUS |
| 重启原因 | `OdinKeyInputDxe` 会写 IMEM 与 PMIC restart reason |
| 实验代码 | 未启用驱动含有原始 USB/PHY 操作、文件写入或自动复位，不应直接加入默认 DSC |
| 触摸固件操作 | `FtsProtocol.c` 含未使用的 flash 路径；默认启动流程不调用 |
| 厂商二进制 | `Binaries/odin`、面板 XML、配置文件与 EFI 模块均不发布 |
| 许可证 | 各文件保留其 SPDX 标识；厂商二进制许可证不因本仓源码许可证而改变 |

## 相关文档

| 文档 | 用途 |
| --- | --- |
| [PORTING-odin.md](Platforms/Xiaomi/odinPkg/PORTING-odin.md) | 板级差异、构建状态与限制 |
| [Firmware-Binaries.md](Platforms/Xiaomi/odinPkg/Firmware-Binaries.md) | 厂商输入边界与提取来源 |
| [ACPI/README.md](ACPI/README.md) | DSDT 来源、设备窗口与验证方式 |
| [OPERATIONS.md](OPERATIONS.md) | 整理、构建与发布操作记录 |
