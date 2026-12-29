# NBTEVO-CARPLAYHUD H5 · 6WB + NBTEVO

[English](README.md) · 简体中文 · [下载 H5](https://github.com/JasonPanJ/NBTEVO-CARPLAYHUD/releases/tag/H5) · [安装说明](docs/INSTALL.md#中文) · [实测记录](docs/VALIDATION.zh-CN.md) · [构建说明](docs/BUILD.zh-CN.md)

H5 是本项目首个公开发行版，基于上游 [nbtevo-carplay-advanced **2.0.0-rc.1**](https://github.com/st1ng/nbtevo-carplay-advanced/tree/v2.0.0-rc.1) 集成 HUD Plus，面向配备 **6WB 液晶仪表、NBT Evo 主机和原厂挡风玻璃 HUD** 的宝马车辆。实测来自一辆 2019 款 F36，[固件清单](docs/VALIDATION.zh-CN.md)仅描述该车。其他车型和固件组合尚未验证。

## 显示效果

- **CarPlay 导航中**，在 HUD 菜单选择「箭头」。H5 固定使用原生箭头。测试中导航位图反复出现严重叠图，正式版已移除这条绘制路径。Full HUD 地图视频独立运行，本版未解决 Apple 地图缩放和画面闪烁问题。
- **非导航时**，在 HUD Plus 中勾选「非导航时显示」。可切换完整转速表、仅挡位和驾驶模式、数字转速与分段换挡灯。夜间、SPORT、SPORT+ 统一使用深琥珀色（`#FC4400`），保留日间白色、ECO 蓝色和独立换挡灯颜色。

![HUD Plus 三种布局的日间及夜间预览](docs/hud-plus.png)

**已知问题**　原厂预警仍可能叠在原生导航指引上。两次记录中，服务解除保护后立即请求重绘，文字回执分别在 2.76 秒和 3.12 秒后到达。若原厂信息难以辨认，请安全停车后停用。HUD Plus 读取的数据更新了，换挡和转速变化到实际投影的延迟仍需测量。

## 从上游原版 RC1 升级

新版 Windows 安装流程仅通过离线测试。升级前须已安装**上游原版 2.0.0 RC1 的 HUD 模式**，并使用配套的原版 clusterhud 服务。兼容初装时只指定 `--hud` 的匹配配置。请勿覆盖内部测试版或绕过预检。

1. 阅读[安装及回退说明](docs/INSTALL.md#中文)，保留安装和车辆设置备份。停车，保持供电稳定并结束两套导航。
2. 在 [H5 发行页](https://github.com/JasonPanJ/NBTEVO-CARPLAYHUD/releases/tag/H5)下载 `NBTEVO-CARPLAYHUD-H5.zip` 和 `SHA256SUMS.txt`。核对校验值后，将 ZIP 完整解压至空目录。
3. 运行 `01-Precheck.cmd`。预检通过后在同一目录运行 `02-Install-HUD.cmd`，按提示重启，再运行 `03-HUD-Status.cmd` 检查状态。

如需回退，按[回退说明](docs/INSTALL.md#回退到上游项目)返回[上游项目](https://github.com/st1ng/nbtevo-carplay-advanced#install)。本次只发布一个安装包。

## 源码与反馈

[构建说明](docs/BUILD.zh-CN.md)介绍两个 ARM 动态库和 [RC1 车机端改动](integration/rc1-host.patch)。反馈问题时请注明固件版本、布局、日夜模式、事件顺序和估计延迟。请勿公开原始日志、密码、车辆标识或路线。

本项目使用 [clusterhud-service 0.5.21](https://github.com/st1ng/clusterhud-service/tree/v0.5.21) 和 [HUD Plus 1.0.9](https://github.com/LeongKY/HUD-Plus/tree/v1.0.9)。请保留[适用许可和声明](docs/BUILD.zh-CN.md#来源与许可)，包括上游 PolyForm Noncommercial 条款及 Mapbox 署名。
