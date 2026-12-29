# NBTEVO-CARPLAYHUD · 6WB + NBTEVO

English · [简体中文](README.zh-CN.md) · [Build](docs/BUILD.md) · [Validation](docs/VALIDATION.md)

Based on upstream [nbtevo-carplay-advanced **2.0.0-rc.1**](https://github.com/st1ng/nbtevo-carplay-advanced/tree/v2.0.0-rc.1). Designed for BMW vehicles with a **6WB digital cluster, an NBT Evo head unit and a factory windshield HUD**. H5 Native retains H4 native CarPlay turn arrows and shows HUD Plus gear and RPM information when navigation is idle.

[Vehicle observations and firmware versions](docs/VALIDATION.md) come from one 2019 F36. Other models and firmware combinations remain unverified. `F36.7` is the existing build identifier. The paired upgrade requires a matching custom H4 installation.

**Already switched the original H5 to native arrows with `05-Use-H4-Arrows.cmd`? No reinstall is needed.** The original H5 bitmap guidance repeatedly overlapped on the test vehicle. The tester switched back to H4 arrows while keeping H5 HUD Plus. This release uses that configuration for all arrow-mode sessions. The new packages have not yet been tested on the car.

[Release & checksums](https://github.com/JasonPanJ/NBTEVO-CARPLAYHUD/releases/tag/F36.7-H5-native) · [Installation and recovery](docs/INSTALL.md) · [Host integration](integration/rc1-host.patch)

## What changes

**CarPlay guidance.** Select **HUD → Turn-by-turn arrows**. The public service uses only H4 native vector arrows for this mode. It ignores saved bitmap preferences. The failed bitmap experiment and the renderer switch scripts are excluded from this release. The instrument cluster, Full HUD map and Apple Maps zoom behavior retain the H4 implementation.

**Factory warnings still need verification.** On H4, HUD Plus yielded to factory warnings, but warnings could still overlap CarPlay directions. Check both visibility and recovery on H5-native.

**HUD Plus is unchanged from H5.** Enable **Show when not navigating** to choose a full tachometer, gear and drive mode only, or digital RPM with shift lights. H5 adjusts sampling to the arrival of vehicle data and checks display replies more frequently while sending frames. Night, SPORT and SPORT+ share deep amber (`#FC4400`). Standard daytime white, ECO blue and the separate shift lights remain.

![HUD Plus layout previews with daylight above and night below](docs/hud-plus.png)

## Using the paired Windows packages

Use the new pair only for **matching custom F36.7-H4 ↔ F36.7-H5-native**. **Do not install either package directly over the original H5.** For that build, keep its own rollback package. Stock RC1 and other builds are outside this upgrade path. A GitHub source archive cannot serve as an installer.

The new folders include “-native”. The install record is shared with original H5. Keep the complete pair from the `F36.7-H5-native` tag separate from older packages.

1. Park, maintain stable power and ENET, and retain your FSC, coding and installation backups. End both navigation sessions, disable **Show when not navigating** temporarily and exit settings.
2. Extract each package separately. Run `01-Precheck.cmd` in the selected folder. It uploads temporary files and checks the service. Stop on any error or version mismatch.
3. Run the second script from that same folder. Follow the reboot prompt, then run `03-HUD-Status.cmd` and verify the target version. Re-enable HUD Plus if desired.

| Direction | Package folder | Second script |
|---|---|---|
| H4 → H5-native | `F36-HUD-rc1-f36.7-H5-native` | `02-Install-HUD.cmd` |
| H5-native → H4 | `F36-HUD-f36.7-H5-native-to-f36.7-H4` | `02-Restore-H4.cmd` |

Both use `--hud --cluster chs`. A full rollback restores H4 programs. Settings may persist.

## Testing and contributions

Check the first turn, lane guidance, street names and clearing at route end while parked. If a warning occurs naturally, note whether it remains legible and whether current guidance returns. If the display obscures factory information, stop safely and disable the feature or roll back.

For a report, distinguish original H5 with native arrows from H5-native. Include the vehicle model, 6WB and NBT Evo firmware versions, HUD Plus layout and observed behavior. Keep raw logs, backups, credentials, vehicle identifiers and route details private. Display acknowledgements alone cannot establish when a driver saw a frame.

H5-native builds on [clusterhud-service](https://github.com/st1ng/clusterhud-service) 0.5.21 and [HUD Plus](https://github.com/LeongKY/HUD-Plus/tree/v1.0.9) 1.0.9. Preserve the applicable licenses and notices, including the upstream PolyForm Noncommercial terms and Mapbox artwork attribution.
