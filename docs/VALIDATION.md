# NBTEVO-CARPLAYHUD · H5 validation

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

## What happened on the windshield

In the development build, bitmap turn guidance repeatedly overlapped earlier content. The tester restored native arrows while keeping H5 HUD Plus. The [first H5 release](https://github.com/JasonPanJ/NBTEVO-CARPLAYHUD/releases/tag/H5) uses that combination and removes the bitmap turn renderer. The new stock RC1 to H5 installer has only been tested offline. The traces below were captured before repackaging.

### Factory warnings and recovery

Three exports contained nine distinct factory HUD takeovers, each followed by a resume. Only two matched the service's warning heuristic (two C07 requests from the same external client). The messages do not identify a specific camera or warning type. Six earlier events predate the retained service trace. One other 6.40 s takeover during bitmap navigation had no matching warning signature.

| Native guidance event | Protected period | Release after last 210 | Redraw request after release | 20E acknowledgement after release | Text acknowledgement after release |
|---|---:|---:|---:|---:|---:|
| A | 10.77 s | 1.41 s | 0 ms | 1.82 s | 2.76 s |
| B | 23.55 s | 1.41 s | 0 ms | 2.34 s | 3.12 s |

During both periods, the trace shows no new full guidance draw or 20E swap. One late 21D in the second period could have been in flight. The service avoids clearing the shared area while BMW owns it to protect the warning. Prior content can remain visible. Recovery began immediately after release, but the first text replies came 4.17 and 4.53 s after the last 210. Neither the last 210 nor an acknowledgement establishes the exact moment a warning disappeared from the glass. Overlap and delayed recovery remain open.

### HUD Plus timing

The table compares deduplicated data from four earlier exports and three H5 exports. The driving conditions and display activity were not controlled.

| Median measured interval | Earlier baseline | H5 | Observations per group |
|---|---:|---:|---:|
| Maximum sample age per roughly 5 s window | 99 ms | 13.5 ms | 53 / 48 |
| Consecutive HUD Plus C05 replies less than 1 s apart | 516 ms | 463 ms | 410 / 386 |
| All successive HUD Plus C05 replies | 569 ms | 573 ms | 552 / 604 |
| C05 to 20E with one swap between C05 replies | 262 ms | 262 ms | 506 / 479 |

The active-update interval fell about 10%. The overall interval and swap delay barely changed. Only three gear changes were recorded on H5. No timestamp connects a gear or RPM change directly to a projected frame. Visible latency remains unmeasured.

## Offline checks and remaining tests

- Rebuilt the ARM service and addon, compared both against the release, checked the service ABI, simulated 6WB and MOST, and verified the archive manifest and original RC1 comparison file.
- Exercised the stock HUD-only upgrade with and without explicit `--cluster chs`, rejection of incompatible inputs and recovery after an interrupted installation in simulation.
- Check first arrows, road names, lane guidance, cancellation, layout changes and night/SPORT transitions while parked. For naturally occurring alerts, distinguish overlap, premature replacement and delayed recovery. If a warning is obscured, stop safely and disable the feature.
- Further work needs synchronized measurements of the cluster, HUD and service replies. Keep traces and identifiable images private.
