# NBTEVO-CARPLAYHUD · 6WB + NBTEVO · H5 Native

**English** · [中文说明](#中文说明)

Based on upstream [nbtevo-carplay-advanced **2.0.0-rc.1**](https://github.com/st1ng/nbtevo-carplay-advanced/tree/v2.0.0-rc.1). See the [test configuration](VALIDATION.md) for the firmware versions observed on one vehicle. Other vehicles with the same hardware still need testing.

For an existing custom **F36.7-H4** installation on NBT Evo with 6WB and HUD. This is an experimental paired upgrade. The public build keeps H5 HUD Plus and uses H4 native arrows. The earlier H5 navigation bitmap repeatedly overlapped other HUD content on a vehicle. It is excluded. Factory warnings can still overlap native guidance. This build has been tested offline only.

**Already on the earlier H5 with `05-Use-H4-Arrows.cmd` applied?** Keep that configuration and use your original H5 rollback if needed. The two H5 services differ even though the install record says H5. Do not mix packages or install either of these over original H5, stock RC1 or other versions.

| Current → target | Extracted folder | After precheck |
|---|---|---|
| H4 → H5 Native | `F36-HUD-rc1-f36.7-H5-native` | `02-Install-HUD.cmd` |
| H5 Native → H4 | `F36-HUD-f36.7-H5-native-to-f36.7-H4` | `02-Restore-H4.cmd` |

1. Verify both **Native** release downloads against the release checksums and extract each to its own empty folder. Keep the pair together. Back up FSCs, coding and the existing installation. Both packages retain the public RC1 installer's default SSH login. Use only with your own authorized head unit on a trusted connection.
2. Park, ensure stable power and ENET, end BMW and CarPlay guidance, disable HUD Plus temporarily and close settings. Run `01-Precheck.cmd` in the appropriate folder. This uploads temporary files. Stop on any error or mismatch.
3. Use the second script in that same folder. Follow the reboot prompts and run `03-HUD-Status.cmd`. Check the target version. H5 Native reports `H5 Native (H4 arrows only)` as its package mode. A retained log entry alone cannot confirm the active build.
4. Set the HUD to **Turn-by-turn arrows**. Re-enable HUD Plus for non-navigation if desired. Verify parked first. If the HUD obscures warnings, stop safely and disable the feature or use the matching rollback. Keep backups and raw logs private.

## 中文说明

项目基于上游 [nbtevo-carplay-advanced **2.0.0-rc.1**](https://github.com/st1ng/nbtevo-carplay-advanced/tree/v2.0.0-rc.1)。已核实的固件版本见[实测配置](VALIDATION.zh-CN.md)。相同硬件的其他车型仍需验证。

仅用于已安装定制 **F36.7-H4** 的 NBT Evo、6WB 和 HUD 组合。公开测试版保留 H5 的 HUD Plus，导航沿用 H4 原生箭头。原 H5 导航位图在实车上反复叠图，公开版已移除该功能。原生箭头仍可能与原厂预警叠图。这个新构建仅通过离线验证。

**如果原 H5 已执行 `05-Use-H4-Arrows.cmd`，保持现状即可。** 需要回退时请用原 H5 的配套回退包。两个版本的安装记录都写 H5，服务文件不同。下列两个包均不可直接用于原 H5、原版 RC1 或其他版本，切勿混用。

| 当前版本 → 目标 | 解压后的目录 | 预检成功后 |
|---|---|---|
| H4 → H5 Native | `F36-HUD-rc1-f36.7-H5-native` | `02-Install-HUD.cmd` |
| H5 Native → H4 | `F36-HUD-f36.7-H5-native-to-f36.7-H4` | `02-Restore-H4.cmd` |

1. 用发布页校验值核对两个 **Native** 压缩包，各自解压到空目录，配套保留。备份 FSC、编码及原安装文件。两个包沿用上游公开 RC1 安装器的默认 SSH 自动登录方式，仅限在可信连接中用于本人有权限操作的车机。
2. 停车并保持供电和 ENET 稳定。结束原厂与 CarPlay 导航，暂时关闭 HUD Plus 并退出设置。在对应目录运行 `01-Precheck.cmd`，预检会上传临时文件。发现报错或版本不符请停止。
3. 在同一目录运行表中第二步脚本，按提示重启，再运行 `03-HUD-Status.cmd` 核对目标版本。公开版状态脚本提示 `H5 Native (H4 arrows only)`，单凭历史日志无法确认当前运行版本。
4. HUD 选择「箭头」，按需重新开启 HUD Plus 的「非导航时显示」。先停车验证。若遮挡预警，安全停车后停用或用配套包回退。请勿公开备份、原始日志和车辆信息。

[GitHub · F36.7-H5 Native](https://github.com/JasonPanJ/NBTEVO-CARPLAYHUD/releases/tag/F36.7-H5-native)
