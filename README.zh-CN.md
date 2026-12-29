# NBTEVO-CARPLAYHUD · 6WB + NBTEVO

[English](README.md) · 简体中文 · [构建说明](docs/BUILD.zh-CN.md) · [验证记录](docs/VALIDATION.zh-CN.md)

基于上游 [nbtevo-carplay-advanced **2.0.0-rc.1**](https://github.com/st1ng/nbtevo-carplay-advanced/tree/v2.0.0-rc.1)，面向配备 **6WB 全液晶仪表、NBT Evo 主机及原厂挡风玻璃 HUD** 的 BMW 车辆。H5 Native 保留 H4 原生 CarPlay 导航箭头，非导航时可显示 HUD Plus 挡位与转速。

现有[实车记录与固件版本](docs/VALIDATION.zh-CN.md)来自一辆 2019 款 F36，其他车型和固件组合尚待验证。`F36.7` 是已有构建编号。配套升级包只接受匹配的定制 H4 安装。

**原 H5 已用 `05-Use-H4-Arrows.cmd` 切回原生箭头的车辆，无需重装。** 原 H5 导航位图在实车上持续叠图。测试车已切回 H4 原生箭头，保留 H5 HUD Plus。公开版将这一组合固定在服务中。新安装包尚未实车验证。

[配套下载与校验值](https://github.com/JasonPanJ/NBTEVO-CARPLAYHUD/releases/tag/F36.7-H5-native) · [安装与回退](docs/INSTALL.md) · [车机端改动](integration/rc1-host.patch)

## 主要变化

**CarPlay 指引。** 在车机中选择 **HUD → 箭头**。公开版在此模式下只使用 H4 原生矢量箭头，忽略已保存的位图偏好。实测失败的导航位图方案和切换脚本均不随本版发布。仪表、Full HUD 地图及 Apple 地图缩放逻辑沿用 H4。

**原厂预警仍需验证。** H4 实测时 HUD Plus 能正常让位给原厂预警，但预警与 CarPlay 指引仍可能叠图。H5-native 还需检查预警是否完整可见、结束后能否恢复当前内容。

**HUD Plus 沿用 H5。** 勾选「非导航时显示」，可选择完整转速表、仅显示挡位和驾驶模式，或数字转速和换挡灯。H5 根据车辆数据到达时间调整采样，发送画面时更频繁地检查显示回执。普通夜间、SPORT 和 SPORT+ 共用深琥珀主色（`#FC4400`），保留普通日间白色、ECO 蓝色及独立换挡灯配色。

![HUD Plus 三种布局预览，上排日间，下排夜间](docs/hud-plus.png)

## 使用配套 Windows 安装包

新配套包仅适用于**匹配的定制 F36.7-H4 与 F36.7-H5-native 之间的升级和回退**。**请勿在原 H5 上直接使用这两个包。** 原 H5 请保留其原配回退包。原版 RC1 及其他版本不适用此流程。GitHub 源码压缩包无法直接用于安装。

新目录名带有 native，车机安装记录与原 H5 相同。请将 `F36.7-H5-native` 标签对应的完整升级包和回退包与旧包分开存放。

1. 停车，保持供电和 ENET 连接稳定，保留 FSC、车辆编码和已有安装备份。结束原厂及 CarPlay 导航，暂时取消「非导航时显示」，退出设置。
2. 将两个包分别解压到独立目录。在所选目录运行 `01-Precheck.cmd`。预检会上传临时文件并核对显示服务。出现错误或版本不符时请停止。
3. 从同一目录运行下表中的第二步脚本。按提示重启，运行 `03-HUD-Status.cmd` 核对目标版本。按需重新开启 HUD Plus。

| 方向 | 安装包目录 | 第二步脚本 |
|---|---|---|
| H4 → H5-native | `F36-HUD-rc1-f36.7-H5-native` | `02-Install-HUD.cmd` |
| H5-native → H4 | `F36-HUD-f36.7-H5-native-to-f36.7-H4` | `02-Restore-H4.cmd` |

两个方向均使用 `--hud --cluster chs`。完整回退会恢复 H4 程序，部分设置可能保留。

## 测试与贡献

停车时检查首个转向、车道、路名及结束导航后的清图效果。正常用车中如遇原厂预警，请留意提示是否清晰、结束后是否恢复当前指引。如显示影响原厂信息识别，请安全停车后停用相关功能或回退。

反馈时请注明车型、6WB 与 NBT Evo 固件版本，并区分「原 H5 切回原生箭头」和「H5-native」，注明布局及实际看到的现象。请勿公开原始日志、备份、登录凭据、车辆标识或路线细节。仅凭显示回执无法确定驾驶者看到画面的时间。

H5-native 基于 [clusterhud-service](https://github.com/st1ng/clusterhud-service) 0.5.21 和 [HUD Plus](https://github.com/LeongKY/HUD-Plus/tree/v1.0.9) 1.0.9。请保留各组件适用的许可及声明，包括上游 PolyForm Noncommercial 条款及 Mapbox 图形署名。
