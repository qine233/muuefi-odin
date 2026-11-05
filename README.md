# uefi-odin

小米 MIX 4（`odin`，SM8350-AC / 骁龙 888+）的 UEFI 固件平台包，供 [UniXNU](https://unixnu.com)
栈使用。它是 Mu-Silicium 固件树（`uefi-sheng` 布局）里的一个板级包，不单独编译。

| 项 | 值 |
| --- | --- |
| 基线 | `venusPkg`（Mi 11，同为 SM8350） |
| SoC 类型 | `SOC_TYPE = 2`（SM8350-AC） |
| 平台 GUID | `186335EA-CEB0-4FBC-9604-FE6EDFC62C67` |
| 输出 | `Build/odinPkg/RELEASE_CLANGPDB/FV/SILICIUM_UEFI.fd` |
| 对应设备仓库 | [UniXNU-odin](https://github.com/qine233/UniXNU-odin) |

## 包结构

| 文件 | 状态 |
| --- | --- |
| `Platforms/Xiaomi/odinPkg/odin.dsc` | 完成 |
| `Platforms/Xiaomi/odinPkg/odin.fdf` | 完成（与 venus 仅差包名与 ACPI 表名） |
| `Platforms/Xiaomi/odinPkg/DeviceBuild.py` | 完成（venus 机械改名，无其他改动） |
| `Platforms/Xiaomi/odinPkg/Library/MemoryMapLib/` | 完成 |
| `Platforms/Xiaomi/odinPkg/Library/ConfigurationMapLib/` | 完成（两处板级取值待复核） |
| `Platforms/Xiaomi/odinPkg/Include/{APRIORI,DXE,RAW}.inc` | 完成（99 个 `Binaries/odin` 路径全部命中生成树） |
| `ACPI/Platforms/Xiaomi/odin/AcpiTables.inf` | 完成 |
| `Platforms/Xiaomi/odinPkg/PORTING-odin.md` | 与 venus 的差异清单 |
| `Platforms/Xiaomi/odinPkg/Firmware-Binaries.md` | `Binaries/odin` 的边界与来源 |

`venusPkg/venus.dec` 在上游本身是空文件，本包也不需要 `.dec`。

## 与 venus 的差异

| 项 | venus | odin | 来源 |
| --- | --- | --- | --- |
| `SOC_TYPE` | 0 | 2（SM8350-AC） | `venus.dsc` 注释 |
| 面板 | 1440x3200 | 1080x2400 | 本机 `xbl_a` 卷内 `Panel_K8_42_02_0a_amoled_dsc_cmd.xml` |
| 显示保留区 | `0xE2A00000/0x2400000` | `0xEA600000/0x2300000` | `lahaina.dtsi:484-487` |
| SMBIOS | Mi 11 / venus | Mi MIX 4 / odin | 厂商身份 |
| 平台 GUID | `03624C85-…` | `186335EA-…` | 本包 |
| 自定义显示驱动 | 0 | 0（与 venus 一致，走固件 GOP） | 见 PORTING |

## 依赖的板级事实

| 事实 | 值 | 来源 |
| --- | --- | --- |
| SoC | SM8350-AC，8 核，亲和 `0x0..0x700` | `lahaina.dtsi:63-207` |
| DRAM 基址 | `0x80000000`（HYP 保留区同址） | `lahaina.dtsi:298-300` |
| 面板 | 1080x2400，DSC 1.1 slice 1080x12、1 片/包，命令模式，60/90/120 Hz | 本机卷内 Panel_K8 XML + 实机设备树 |
| 连续 splash | `0xEA600000/0x2300000` | `lahaina.dtsi:484-487` |
| UFS 主机 | `0x1d84000` + ICE `0x1d88000` + HWKM `0x1d90000` | `lahaina.dtsi:3038-3043` |
| 触摸总线 | FocalTech on GENI SE11，`0xa8c000/0x4000`，GIC_SPI 356 | `lahaina-qupv3.dtsi:570-589` |
| GPU | Adreno 660，chipid `0x06060000`，GMU `0x3d6a000` | `lahaina-gpu.dtsi` |
| Wi-Fi | `qcom,cnss-qca6490` on PCIe0 | `lahaina.dtsi:4994-5026` |

设备侧同源描述是
[UniXNU-sm8350-common/dts/sm8350.dtsi](https://github.com/qine233/UniXNU-sm8350-common/blob/main/dts/sm8350.dtsi)，
板级记录是 [UniXNU-odin/FACTS.md](https://github.com/qine233/UniXNU-odin/blob/main/FACTS.md)。

## 已提取的本机输入（2026-11-06）

| 输入 | 来源 | 条目 |
| --- | --- | --- |
| `Binaries/odin/**` | 本机 `xbl_a` 内 0x93000 处 2564096 B 的 EDK II 卷 | 94 个 AArch64 模块 + 51 个 raw 文件 |
| `Binaries/odin/RawFiles/Panel_K8_42_02_0a_amoled_dsc_cmd.xml` | 同卷 freeform，GUID `6FF4EF1B-…B298` | `RAW.inc` 已登记 |
| `uefipil.cfg` / `QcomChargerCfg.cfg` / `BATTERY.PROVISION` / `SecParti.cfg` | 同卷，GUID 与 venus 包逐字节一致 | `RAW.inc` 已登记 |
| 提取方式 | `UNIXNU_UEFI=../uefi-odin python3 ../UniXNU-odin/scripts/import-odin-uefi.py` | 只读，产物不入库 |

`ABL` 里没有 DXE 驱动：`abl_a` 的单一卷只有一个 LZMA 的 `LinuxLoader`。

## 仍需的本机输入

| 输入 | 来源 | 不入库的原因 |
| --- | --- | --- |
| Mu-Silicium 树本体（`Common/Mu`、`Silicon/Qualcomm`、`Silicium-ACPI`…） | `[firmware] submodules` 已声明，构建时初始化 | 上游检出，不入本仓 |
| 零售固件包 URL 与 MD5 | 官方发布页（MIX 4 只有中国区 `CNXM` 包，官方只列 MD5） | 写入 `board.toml [firmware.image]` |

## 本仓已带的检出树输入

| 文件 | 来源 | SHA-256 | 被谁读 |
| --- | --- | --- | --- |
| `BootShim/BootShim.S` | `uefi-sheng@66421cb7bb5694843aec8de1ca3d1de4c20cca38`，逐字节 | `e3c053fe31bda28780c048b7144cdd407576234bd344bcc2f405f6a985aeb552` | `bootimg.py` 编译它并断言 `_Payload` 是最后一字节 |
| `Resources/Scripts/mkbootimg.py` | 同上，逐字节 | `55037fd1a6d6cd861add76c2083d5d4321373bf714acae3f6a40deb004c27d47` | `cli.need_uefi` 用它判断目录是不是 Mu 检出 |
| `Resources/Configs/odin.toml` | 本板 `MemoryMapLib` 实测：`FD Reserved 0x9FC00000/0x100000`、`UEFI FD 0x9FD00000/0x200000` | -（本仓文本） | `[uefi_fd]` 编进 shim，`build` 按 `size` 校验 FD 长度 |
| `ACPI/Platforms/Xiaomi/odin/DSDT.asl` + `DSDT.aml` | 本机不产 ACPI 表（`/sys/firmware/acpi/tables` 不存在，`xbl_a` 内零个 ACPI 签名），依 `facts/odin-fdt.dts` 撰写；16 设备（8 CPU + 8 外设）、18 个寄存器窗口、5 个中断 | 本 port 自己的板级描述，入库 | `check-odin-dsdt.py` 重编译并逐项对照本机设备树 |

`PcdSmbiosSystemRetailSku` 已填 `2106118C`（本机 `ro.product.model`）；本机
`ro.boot.hardware.sku` 与 `androidboot.hardware.sku` 都是 `odin`。

## 构建

| 步骤 | 命令 | 前置 |
| --- | --- | --- |
| 准备环境 | `python3 setup_env.sh` | 固件树检出完整，子模块就位 |
| 编译 | `python3 build_uefi.py -p odinPkg -t RELEASE` | `Binaries/odin/` 已生成，Mu 子模块就位（`odin/DSDT.aml` 已在本仓） |
| 取产物 | `Build/odinPkg/RELEASE_CLANGPDB/FV/SILICIUM_UEFI.fd` | 成功编译 |

`odin.fdf` 的 `FD_BASE`、`FD_SIZE`、`FD_BLOCKS` 来自基线仓库的 lahaina SoC 配置，板级不覆盖。

## 状态

| 检查 | 结果 |
| --- | --- |
| 源文件齐全 | 是（`.dsc/.fdf/DeviceBuild.py/MemoryMapLib/ConfigurationMapLib/Include/ACPI`） |
| 相对 venus 的差异 | 已逐项列出并引用来源 |
| 与 ADT / 设备树一致 | 已用 ACPI 交叉核对（UFS、SMMU、UART、mdss、gfx、GPU_CC、GENI） |
| 实际编译 | 未进行 |
| 实机刷写 | 未进行 |

阻塞项与差异细节见
[PORTING-odin.md](Platforms/Xiaomi/odinPkg/PORTING-odin.md)，二进制边界见
[Firmware-Binaries.md](Platforms/Xiaomi/odinPkg/Firmware-Binaries.md)。
