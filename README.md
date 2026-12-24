# SLAMMIN' MARSHALL SLP – CAPTURE SELECTOR

A Windows x64 VST3 capture selector for the supplied SLAMMIN' MARSHALL SLP power-amp NAM captures.

> **Development status:** repository bootstrap / engineering scaffold. This first commit does not contain a working NAM inference implementation or a releasable VST3 binary. Do not use it as a plugin yet. The next engineering milestone is integrating and validating the official NeuralAmpModelerCore engine against the supplied 46 models.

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

This grid exists for each Master Volume setting, giving 23 captures per setting and 46 total. Missing combinations must be disabled, never substituted.

## Planned architecture

- VST3 plug-in and UI: JUCE, CMake, C++20.
- NAM inference: official [NeuralAmpModelerCore](https://github.com/sdatkinson/NeuralAmpModelerCore), not a hand-written approximation.
- Engine version: pin a tested Core release/commit in the dependency configuration before release.
- Build: Windows 2022 GitHub Actions workflow, x64.
- State: selected folder, current capture identity, parameter values, favourites, MIDI program map and REAPER project state.
- Audio processing: perform model I/O and any model preparation off the audio thread; publish ready instances safely; no file I/O, allocation, locks or model construction on the audio thread. Implement click-safe transition/crossfade only after the Core lifecycle and processing APIs are verified.

## Build status

The CI workflow in this repository is intended to bootstrap the Windows toolchain and compile the VST3 after the implementation and pinned dependencies are added. A green workflow for this scaffold alone would not demonstrate NAM audio processing correctness.

## License

The project intends to use the **GNU Affero General Public License v3.0 or later (AGPL-3.0-or-later)**. See [LICENSE](LICENSE). Third-party libraries retain their own licences; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). The supplied NAM capture files are not included and remain subject to their owner's terms.
