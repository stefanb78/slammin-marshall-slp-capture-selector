# SLAMMIN' MARSHALL SLP – CAPTURE SELECTOR

A Windows x64 VST3 capture selector for the supplied SLAMMIN' MARSHALL SLP power-amp NAM captures.

> **Development status:** implementation is in progress. The source contains official NeuralAmpModelerCore integration, sample-rate adaptation, capture scanning, and staged model switching, but the Windows build and actual capture load/render path are not yet fully validated. There is no release-ready VST3 binary yet.

## Capture inventory

The supplied archive contains 46 mono, 48 kHz NAM 0.7.0 files. Each is a `SlimmableContainer` containing two WaveNet submodels. The filename format is:

`SLAMMIN_MARSHALL_SLP_PA_MV{5|9}_P{0..9}_D{0..9}_S.nam`

The UI-facing Master Volume values are **5** and **10**; the latter maps to the file token **MV9**. Only real files are selectable. See [captures/manifest.json](captures/manifest.json).

| Presence | Depth values present |
|---:|---|
| 0 | 0, 3, 5, 8 |
| 3 | 0, 3, 5, 8 |
| 5 | 0, 3, 5, 8, 9 |
| 8 | 0, 3, 5, 8, 9 |
| 9 | 0, 3, 5, 8, 9 |

This grid exists for each Master Volume setting, giving 23 captures per setting and 46 total. Missing combinations are disabled, never substituted.

## Engine and build

- Plug-in framework: JUCE 8, VST3, CMake, C++20.
- NAM inference: official [NeuralAmpModelerCore](https://github.com/sdatkinson/NeuralAmpModelerCore), pinned to v0.6.2 in CMake.
- Sample-rate conversion: AudioDSPTools Lanczos resampling container, based on the resampling wrapper pattern in the official NAM plug-in.
- CI: Windows 2022 GitHub Actions x64 build.
- Local build: see [BUILDING.md](BUILDING.md) and run `./build.ps1` from a Visual Studio 2022 Developer PowerShell.

Passing CI does not replace loading the captures, rendering test audio, checking audio-thread safety, or testing in REAPER.

## Project documents

- [Windows installation](INSTALL_WINDOWS.md)
- [User guide](USER_GUIDE.md)
- [Build instructions](BUILDING.md)
- [Development status](docs/DEVELOPMENT_STATUS.md)
- [Capture manifest](captures/manifest.json)

## Local NAM validation

After building on Windows, validate the actual model files without uploading them to GitHub:

```powershell
.\build.ps1 -CaptureFolder "C:\Path\To\Extracted\NAM"
```

The smoke test loads each capture through official NeuralAmpModelerCore, resets/prewarms it, renders a short impulse block and checks the output samples. The NAM archive is not distributed in this repository.

## License

Project code is intended to be licensed under **GNU AGPLv3 or later**. Third-party libraries retain their own licences; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). The supplied NAM capture files are not included and remain subject to their owner's terms.
