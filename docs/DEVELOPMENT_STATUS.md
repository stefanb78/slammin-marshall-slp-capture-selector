# Development status

Last updated: 2026-12-24

## Confirmed capture archive inventory

- 46 NAM 0.7.0 captures, 23 for file token MV5 and 23 for MV9.
- UI Master Volume values are 5 and 10; UI value 10 maps to filename token MV9.
- Presence values supplied: 0, 3, 5, 8, 9.
- Depth values vary by Presence. The exact grid is in `captures/manifest.json`.
- Every model is a 48 kHz `SlimmableContainer` with two internal WaveNet submodels.
- The inspected model config declares one input and one output channel. The filename suffix `_S` is not interpreted as stereo.

## Implemented in source (not yet release-validated)

- JUCE VST3 project and CMake dependency configuration.
- Capture filename parser, exact combination filter, and unit test for the capture inventory.
- Source integration with official NeuralAmpModelerCore v0.6.2 via `nam::get_dsp`.
- Mono NAM processing adapter using the AudioDSPTools Lanczos resampling container.
- Background model loading and staged audio-thread pointer handoff with transition crossfade.
- Basic UI, folder scanning, rescan, selected filename/status, and REAPER project state for folder/parameters.
- Preliminary MIDI Program Change mapping to sorted capture-list entries.
- Favourite filenames can be toggled from the editor and are saved in REAPER project state.
- Added an optional local NAM smoke test that loads and renders user-supplied model files outside the audio thread.

## Not yet verified / remaining work

- The official Core has not yet successfully loaded one of the supplied NAM files in this plug-in build.
- Windows x64 CI has not yet passed. Earlier runs exposed an MSBuild target-name parsing issue and a test-file commit-order issue; these are being addressed.
- No audio has been rendered through the supplied models from this plug-in.
- Sample-rate change, model retirement and crossfade behaviour still require compiler, stress and real-time validation.
- Stereo input is downmixed to mono before NAM; mono model output is duplicated to the output channels.
- The optional smoke test has not yet been run against the supplied 46-file archive.
- Favourites are filename-based; a browse/filter list for favourites is not implemented.
- Complete MIDI mapping UX, installer packaging and final REAPER testing are not complete.
- No release-ready VST3 binary is available.

Until Windows CI and NAM load/render tests pass, this must be treated as a development build, not a usable release.
