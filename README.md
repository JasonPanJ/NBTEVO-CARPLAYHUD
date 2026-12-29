# NBTEVO-CARPLAYHUD H5 · 6WB + NBTEVO

English · [简体中文](README.zh-CN.md) · [Download H5](https://github.com/JasonPanJ/NBTEVO-CARPLAYHUD/releases/tag/H5) · [Installation](docs/INSTALL.md) · [Field results](docs/VALIDATION.md) · [Build](docs/BUILD.md)

H5 is the first public release of this independent project. It adds HUD Plus to [nbtevo-carplay-advanced **2.0.0-rc.1**](https://github.com/st1ng/nbtevo-carplay-advanced/tree/v2.0.0-rc.1) for BMWs with a **6WB digital cluster, NBT Evo head unit and factory windshield HUD**. Field observations come from one 2019 F36. [Firmware details](docs/VALIDATION.md) describe that vehicle only. Compatibility with other combinations remains unverified.

## What appears on the HUD

- **During CarPlay navigation**, choose **Turn-by-turn arrows**. H5 uses native arrows for every session. An experimental bitmap renderer repeatedly left overlapping directions on the windshield and has been removed from turn guidance. Full HUD video remains separate. H5 does not address Apple Maps zoom or map flicker.
- **Between routes**, enable **Show when not navigating** in HUD Plus. Choose the full tachometer, compact gear and drive mode, or digital RPM with shift lights. Night, SPORT and SPORT+ share deep amber (`#FC4400`). Daytime white, ECO blue and the separate shift lights remain.

![HUD Plus layout previews in day and night colors](docs/hud-plus.png)

**Known limitation.** A factory warning can still overlap native guidance. In two recorded events the service requested a redraw as soon as it released the HUD, but text acknowledgements arrived 2.76 and 3.12 seconds later. If factory information is obscured, stop safely and disable the feature. HUD Plus reads fresher data. Visible gear and RPM latency still needs measurement.

## Upgrade from stock RC1

The new Windows installer has passed offline tests only. It requires the **original upstream 2.0.0 RC1 HUD-only installation** with the matching clusterhud service. It accepts the original `--hud` configuration for a compatible cluster. Do not install over a private test build or bypass a failed check.

1. Read [Installation and return to upstream](docs/INSTALL.md). Back up the installation and vehicle settings. Park, maintain stable power and end both navigation sessions.
2. Download `NBTEVO-CARPLAYHUD-H5.zip` and `SHA256SUMS.txt` from the [H5 release](https://github.com/JasonPanJ/NBTEVO-CARPLAYHUD/releases/tag/H5). Verify the digest and extract the entire ZIP to an empty directory.
3. Run `01-Precheck.cmd`. Only after it succeeds, run `02-Install-HUD.cmd` from the same folder. Follow the restart prompt and check `03-HUD-Status.cmd`.

For recovery, follow the [return instructions](docs/INSTALL.md#return-to-upstream) and the [upstream project](https://github.com/st1ng/nbtevo-carplay-advanced#install). The release has one installer.

## Source and reports

[Build notes](docs/BUILD.md) cover the two ARM libraries and the [RC1 host changes](integration/rc1-host.patch). When reporting a problem, include firmware versions, layout, lighting, event order and estimated delay. Remove personal data, credentials, logs and route information.

Built on [clusterhud-service 0.5.21](https://github.com/st1ng/clusterhud-service/tree/v0.5.21) and [HUD Plus 1.0.9](https://github.com/LeongKY/HUD-Plus/tree/v1.0.9). Retain the applicable [licenses and notices](docs/BUILD.md#attribution), including the upstream PolyForm Noncommercial terms and Mapbox attribution.
