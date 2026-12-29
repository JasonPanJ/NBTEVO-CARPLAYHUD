# Rebuilding the two H5 Native binaries

[Project](../README.md) · [简体中文](BUILD.zh-CN.md) · [Checks](VALIDATION.md)

This **6WB + NBTEVO** project is based on upstream [nbtevo-carplay-advanced **2.0.0-rc.1**](https://github.com/st1ng/nbtevo-carplay-advanced/tree/v2.0.0-rc.1). Source paths and build filenames retain the historical `F36` identifier.

The Windows build compiles the two ARMv7 shared libraries that changed relative to F36.7-H4. The other plugin change is the addon version in `addon.ini`. No vehicle, BMW libraries or SSH session are involved. The menu, route hook, video plugin and Windows installer executable are carried forward from the matching H4 package.

## Requirements and commands

Tested with Python 3.14.5, Node.js 24.24.0 and the x64 UCRT archive from [LLVM-MinGW](https://github.com/mstorsjo/llvm-mingw/releases/tag/20261215) on Windows. No Python or npm dependencies are needed. Use a clean checkout. Adjust the first path to the absolute location of the toolchain’s bin directory, which must include `clang-23.exe`. Put the two [release archives](https://github.com/JasonPanJ/NBTEVO-CARPLAYHUD/releases/tag/F36.7-H5-native) in a sibling directory called `downloads` for the last command. Stop if a step fails.

```powershell
$env:LLVM_MINGW_BIN = (Resolve-Path .build-tools/llvm-mingw-20261215-ucrt-x86_64/bin).Path
python -I -B -X utf8 f36.7-h5-clusterhud/out/build_f36_service.py
python -I -B -X utf8 f36.7-h5-clusterhud/out/check_f36.py
python -I -B -X utf8 f36.7-h5-src/build.py
python -I -B -X utf8 verify_release.py ../downloads --built
```

1. The service build creates a local link stub and compares the resulting dynamic ABI to [the H4 reference](../f36.7-h5-clusterhud/out/h4-abi.txt).
2. The host suite exercises actual guidance geometry against simulated 6WB and MOST endpoints.
3. The addon build reuses the link stub, runs worker and rendering tests and creates `f36.7-h5-src/out/preview/F36.7-H5.html`. Use `--no-preview` to skip Node.
4. The offline verifier checks both ZIPs, their manifests, peer service pairing, scripts and file differences. With `--built` it also compares both local ARM binaries byte for byte. Omit that flag to check downloads without a compiler. See [SHA256SUMS.txt](../SHA256SUMS.txt).

## Integration and scope

- [Service](../f36.7-h5-clusterhud/src/svc/core.c) builds on [clusterhud-service 0.5.21](https://github.com/st1ng/clusterhud-service/tree/v0.5.21). After a HUD Plus submission it polls for replies at 20 ms for up to 650 ms, subject to factory ownership. Navigation stays on the H4 drawing path.
- [Worker](../f36.7-h5-src/rev.c) needs the F36 host's timestamped gear, RPM, drive mode and navigation snapshot. The host aims to publish every 100 ms. Stale samples or conflicting display owners suspend output. The three non-navigation layouts use [HUD Plus v1.0.9](https://github.com/LeongKY/HUD-Plus/tree/v1.0.9) glyphs and utilities.
- [Reference host patch](../integration/rc1-host.patch) records the F36 source changes inherited from earlier builds against [RC1](https://github.com/st1ng/nbtevo-carplay-advanced/tree/3351152ff998bb1462a4e81aaaca3c0340f02262), including the telemetry producer, menu handling, video handoff and drawing changes. It is provided for review. It is not needed for the two builds above. A stock host lacks this integration. Changing files in a stock package or substituting one library breaks the pairing.
- [Installer scripts](../installer) mirror the distributed pair and preserve the upstream public SSH default. The prebuilt H4 resources, firmware and original private packaging environment are outside this source build. Use the complete release pair for an eligible installation.

## Attribution

Keep the [license](../LICENSE), [required notices](../NOTICE), [Mapbox ISC notice](../third_party/Mapbox-ISC.txt), [HUD Plus terms](../third_party/HUD-Plus), [clusterhud license](../f36.7-h5-clusterhud/LICENSE) and [notices](../f36.7-h5-clusterhud/NOTICE), and the [OpenH264 license](../third_party/openh264/LICENSE) with their respective components. No affiliation with or endorsement by the upstream maintainers or vehicle manufacturer is implied.
