# 重新构建 H5 Native 的两个程序

[项目说明](../README.zh-CN.md) · [English](BUILD.md) · [验证记录](VALIDATION.zh-CN.md)

本项目基于上游 [nbtevo-carplay-advanced **2.0.0-rc.1**](https://github.com/st1ng/nbtevo-carplay-advanced/tree/v2.0.0-rc.1)，面向 **6WB + NBTEVO**。源码路径和构建文件名中的 `F36` 沿用历史命名。

本流程在 Windows 上编译相对于 F36.7-H4 变更的两个 ARMv7 动态库。插件目录还有一项改动，即 `addon.ini` 版本号。整个过程无需车辆、BMW 库或 SSH 连接。菜单、导航钩子、视频插件和 Windows 安装器程序沿用配套 H4 版本。

## 准备与执行

已验证环境为 Windows、Python 3.14.5、Node.js 24.24.0 和 [LLVM-MinGW](https://github.com/mstorsjo/llvm-mingw/releases/tag/20261215) x64 UCRT 版。无需额外安装 Python 包或 npm 包。在干净的源码目录中执行，将第一行改成含有 `clang-23.exe` 的工具链 bin 目录路径。最后一步需要将[两个发布包](https://github.com/JasonPanJ/NBTEVO-CARPLAYHUD/releases/tag/F36.7-H5-native)放到与源码目录同级的 `downloads` 目录。任一步出错请停止。

```powershell
$env:LLVM_MINGW_BIN = (Resolve-Path .build-tools/llvm-mingw-20261215-ucrt-x86_64/bin).Path
python -I -B -X utf8 f36.7-h5-clusterhud/out/build_f36_service.py
python -I -B -X utf8 f36.7-h5-clusterhud/out/check_f36.py
python -I -B -X utf8 f36.7-h5-src/build.py
python -I -B -X utf8 verify_release.py ../downloads --built
```

1. 编译服务时会生成本地链接占位库，再与 [H4 动态接口清单](../f36.7-h5-clusterhud/out/h4-abi.txt)比对。
2. 主机测试使用实际箭头绘制代码和模拟的 6WB、MOST 接口。
3. 编译 HUD Plus 时会复用链接占位库，执行插件和绘图测试，生成 `f36.7-h5-src/out/preview/F36.7-H5.html`。加上 `--no-preview` 即可跳过 Node。
4. 离线校验工具会检查两个 ZIP、文件清单、服务配对、脚本和插件差异。加上 `--built` 后还会逐字节比对两个 ARM 文件。仅验证下载文件时可省略该参数，无需编译器。校验值见 [SHA256SUMS.txt](../SHA256SUMS.txt)。

## 集成范围

- [服务](../f36.7-h5-clusterhud/src/svc/core.c)基于 [clusterhud-service 0.5.21](https://github.com/st1ng/clusterhud-service/tree/v0.5.21)。每次 HUD Plus 画面提交后，在原厂未接管时以 20 毫秒间隔轮询回执，最长持续 650 毫秒。导航沿用 H4 原生绘图。
- [HUD Plus](../f36.7-h5-src/rev.c)依赖 F36 车机端发布带时间戳的挡位、转速、驾驶模式和导航状态，目标发布周期为 100 毫秒。数据过期或显示权冲突时暂停输出。三种布局使用 [HUD Plus v1.0.9](https://github.com/LeongKY/HUD-Plus/tree/v1.0.9) 的字形和工具函数。
- [车机端参考补丁](../integration/rc1-host.patch)记录 F36 早期版本相对 [RC1](https://github.com/st1ng/nbtevo-carplay-advanced/tree/3351152ff998bb1462a4e81aaaca3c0340f02262) 的数据发布、菜单、视频让位和绘图改动，供代码评审。编译上述两个程序无需应用该补丁。原版缺少相应支持，直接替换单个库会破坏安装配对。
- [安装脚本](../installer)与配套 ZIP 对应，沿用上游公开的 SSH 默认登录方式。本流程不重新编译 H4 预制资源或生成完整安装包，也不含车机固件。实车安装限符合条件的版本，使用完整发布包。

## 来源与许可

请随各自组件保留[许可](../LICENSE)、[必要声明](../NOTICE)、[Mapbox ISC 声明](../third_party/Mapbox-ISC.txt)、[HUD Plus 条款](../third_party/HUD-Plus)、[clusterhud 许可](../f36.7-h5-clusterhud/LICENSE)及[声明](../f36.7-h5-clusterhud/NOTICE)、[OpenH264 许可](../third_party/openh264/LICENSE)。这是独立改版，未经上游或车辆厂商背书。
