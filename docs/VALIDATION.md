# NBTEVO-CARPLAYHUD · H5 Native validation

[Project and installation](../README.md) · [Build](BUILD.md) · [简体中文](VALIDATION.zh-CN.md)

## 6WB + NBTEVO test configuration

This project is based on upstream [nbtevo-carplay-advanced **2.0.0-rc.1**](https://github.com/st1ng/nbtevo-carplay-advanced/tree/v2.0.0-rc.1) ([commit `3351152`](https://github.com/st1ng/nbtevo-carplay-advanced/commit/3351152ff998bb1462a4e81aaaca3c0340f02262)). The saved vehicle software inventory below describes one 2019 F36. Other models and firmware combinations need independent verification.

| Component | Application firmware (SWFL) | Bootloader (BTLD) |
|---|---|---|
| 6WB cluster · `DKOMBI` (0x60) | `007.003.005` · 5 modules | `00003E56` · `007.003.000` |
| NBT Evo · `HU_NBT2` (0x63) | `007.047.001` · 10 modules | `00001FFD` · `007.047.001` |

- DKOMBI SWFL – `00003E5A`, `00003E5B`, `00003E5C`, `00003E5D`, `00003E5E`
- HU_NBT2 SWFL – `00002718`, `00002719`, `0000271A`, `0000271C`, `0000271E`, `0000271F`, `00002720`, `00002721`, `00002722`, `00002727`

The head unit installation backup reports HMI build `NBTevo_ID5_2211_Release ID5_2211-490-2222A Build 13`. The SWFL and BTLD columns identify application and bootloader versions respectively. CAFD coding data is separate.

## Vehicle observations and open checks

| Build | Observation |
|---|---|
| H4 | HUD Plus yielded to factory warnings. Warnings could still overlap CarPlay guidance. Gear and RPM changes appeared slightly behind the cluster. |
| Original H5 | **Bitmap guidance failed.** Images repeatedly overlapped. The tester used the original `05-Use-H4-Arrows.cmd` to restore H4 native arrows while retaining H5 HUD Plus. No reinstall is needed on that configuration. |
| F36.7-H5-native | The public service uses H4 vector arrows only and ignores any saved bitmap preference. HUD Plus is unchanged from H5. The new packages still need in-car validation. The warning overlap issue remains open. |

## Offline verification of the public build

H5-native was rebuilt with the H4 guidance path. The ARM service matched H4's 311 dynamic symbols. The HUD Plus addon matched the original H5 binary byte for byte. Host tests passed 108 stale drawing checks, 380 H4 handoff and drawing checks, 640 6WB checks, 1,303 MOST checks, 46 handle checks and the capability notification test. The HUD Plus sampling, color and layout tests below were rerun with the same results.

The two new 43-file ZIPs passed simulated Windows staging, service replacement, mixed-file rejection and rollback. The 22 installed plugin files in the rollback match H4. The peer file is for comparison only. The old bitmap setting cannot activate a navigation bitmap in this build.

## Earlier offline results for the original H5

The following results apply to the original H5 and its original rollback package only. The simulated transport missed the overlap observed on the windshield. We excluded bitmap guidance and the switch scripts from H5-native.

| Area | What passed |
|---|---|
| Rejected bitmap prototype | The original simulator passed 252 MOST frames and 26,495 checks, including factory takeover and recovery. |
| HUD Plus | 43 warning simulations, 46,200 pairs of adjacent RPM values and 5,115 encoded 6WB frames passed. Color checks covered normal day and night, SPORT, SPORT+, ECO and the separate shift lights. |
| Build and recovery | The ARM service retained all 311 dynamic symbols checked against the original interface. Windows simulations covered precheck, upgrade, mismatched versions, rollback and repeat runs. All 22 installed plugin files in the rollback package matched the H4 baseline byte for byte. |

### What the timing test measures

`test_sampling.c` used a simulated data source with 100 different start offsets per publication interval. It measured the mean time from data publication to a fresh read by HUD Plus.

| Publication interval | Fixed 100 ms polling | H5 adaptive polling |
|---|---:|---:|
| 100 ms | 49.50 ms | 11.72 ms |
| 103 ms | 49.54 ms | 11.52 ms |

The clock stops at the read. Rendering, MOST transfer and projection add time. Neither this test nor a service acknowledgement establishes the delay visible to the driver.

## In-car checks still open

Use the [paired packages](../README.md) only for matching H4 ↔ H5-native. Do not apply either directly to original H5. Park before changing settings or using a computer. Observe warnings only if they occur naturally. If factory information becomes obscured, stop safely and disable the feature or roll back.

- [ ] **Identify the build.** Verify the `F36.7-H5-native` package origin. After reboot, run `03-HUD-Status.cmd`. Both H5 builds share `2.0.0-rc.1-f36.7-h5`, so the installation record alone cannot distinguish them.
- [ ] **Check guidance.** Select **Turn-by-turn arrows** and start an Apple Maps route. Confirm that HUD Plus gives way, the first arrow appears on both displays, and lanes, distance, units and street names remain readable. Compare English and Chinese names where available. Check that ending the route clears the last instruction.
- [ ] **Check factory priority twice.** Observe navigation and HUD Plus separately. Record any overlap or early replacement of the warning. After release, note how long the current content takes to return and whether it waits for the next instruction. A cancelled route must stay cleared. Mark any unobserved case as untested.
- [ ] **Check HUD Plus.** Compare full, compact and digital layouts for leftover pixels and visible gear or RPM lag against the cluster. Check day/night transitions and SPORT or SPORT+ against the speed readout. The amber target is `#FC4400` before quantization. Selecting the S gear range alone does not select SPORT. Use the offline preview for high-RPM lights.
- [ ] **Check rollback if performed.** Use the rollback package paired with the installed build. Verify `2.0.0-rc.1-f36.7-h4` and `F36.7-H4 service started`.

For a public report, distinguish original H5 with native arrows from H5-native. Include layout, lighting, event sequence and approximate visible delay. Label estimates as such. Omit raw logs, credentials, vehicle identifiers, route details and identifiable images.
