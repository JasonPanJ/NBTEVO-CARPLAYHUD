# NBTEVO-CARPLAYHUD H5 · 6WB + NBTEVO

[English](#english) · [中文](#中文)

## English

H5 is the first public release. It uses native CarPlay arrows and HUD Plus when navigation is idle. The source is based on [nbtevo-carplay-advanced 2.0.0-rc.1](https://github.com/st1ng/nbtevo-carplay-advanced/tree/v2.0.0-rc.1). The new installer has only been tested offline. A factory alert may still overlap guidance.

**Upgrade from stock 2.0.0 RC1 in HUD-only mode.** The vehicle must have 6WB, NBT Evo, a windshield HUD and the unmodified RC1 clusterhud service 0.5.21. A missing installation, full mode, a different service or another app sharing the service will block the upgrade. If you already run a private build with native arrows, keep your existing setup. Do not mix files or bypass a failed check.

1. Park, maintain stable power and ENET, and retain FSC, coding and installation backups. End BMW and CarPlay guidance, disable any active addon display and exit settings. Use only an authorized head unit on a trusted connection. The installer retains the upstream default SSH login.
2. Download `NBTEVO-CARPLAYHUD-H5.zip` and `SHA256SUMS.txt`. Verify the ZIP with `Get-FileHash -Algorithm SHA256 .\NBTEVO-CARPLAYHUD-H5.zip` and extract it to an empty folder. Keep all files together.
3. Run `01-Precheck.cmd`. It uploads temporary files and checks the installed version, mode and service. Stop on error. If the check passes, run `02-Install-HUD.cmd` in the same folder. The scripts use `--hud --cluster chs`.
4. Follow the restart prompt. Run `03-HUD-Status.cmd` to check the install record and H5 service startup. The package label alone does not establish what is running. Select **Turn-by-turn arrows** in the HUD menu and enable **Show when not navigating** for HUD Plus if desired. Verify while parked.
5. Keep backups, logs and credentials private. If an alert becomes hard to read, stop safely and disable the feature.

### Return to upstream

Follow the [upstream project’s instructions](https://github.com/st1ng/nbtevo-carplay-advanced#install). Uninstall the current extension first, restart and confirm the shared display service was removed before installing upstream. If another application still needs the service, stop. Installing over the same service version can leave a custom build in place.

## 中文

H5 为首个公开发行版，基于上游 [nbtevo-carplay-advanced 2.0.0-rc.1](https://github.com/st1ng/nbtevo-carplay-advanced/tree/v2.0.0-rc.1)。导航使用原生箭头，非导航时可显示 HUD Plus。新安装流程只通过离线测试，原厂预警仍可能与指引叠图。

**从上游原版 2.0.0 RC1 的 HUD 模式升级。** 需要 6WB、NBT Evo、挡风玻璃 HUD 和原版 RC1 的 clusterhud 0.5.21 服务。未装原版、完整模式、服务文件不匹配或其他应用共用服务时，升级会被拒绝。已使用原生箭头的内部测试车保持现状即可。不要混用文件或绕过预检。

1. 停车并保持供电和 ENET 稳定，保留 FSC、编码和安装备份。结束原厂及 CarPlay 导航，暂时关闭插件画面并退出设置。安装器沿用上游 SSH 默认自动登录，只在可信连接下操作本人有权限的车机。
2. 下载 `NBTEVO-CARPLAYHUD-H5.zip` 和 `SHA256SUMS.txt`。用 `Get-FileHash -Algorithm SHA256 .\NBTEVO-CARPLAYHUD-H5.zip` 核对校验值，解压到空目录，保留完整文件。
3. 运行 `01-Precheck.cmd`。预检会上传临时文件并核对版本、模式与服务。报错时请停止。预检成功后在同一目录运行 `02-Install-HUD.cmd`，脚本已包含 `--hud --cluster chs`。
4. 按提示重启，再运行 `03-HUD-Status.cmd` 核对安装记录与 H5 服务启动信息。仅凭安装包标签无法确认运行状态。在 HUD 菜单选择「箭头」，按需勾选 HUD Plus 的「非导航时显示」，停车验证。
5. 请勿公开日志、密码或车机备份。若显示影响原厂预警识别，请安全停车后停用。

### 回退到上游项目

请按[上游项目说明](https://github.com/st1ng/nbtevo-carplay-advanced#install)操作。先卸载当前扩展，重启并确认显示服务已移除，再安装上游版本。若还有其他应用共用服务，请停止。直接覆盖安装可能保留同版本号的定制服务。
