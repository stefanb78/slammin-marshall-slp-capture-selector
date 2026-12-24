# Development status

Last updated: 2026-12-24

## Confirmed from the supplied archive

- 46 NAM files, all matching the SLAMMIN SLP power-amp filename pattern.
- 23 captures for each Master Volume file token (MV5 and MV9).
- User-facing Master Volume selector: 5 and 10; UI value 10 maps to file token MV9.
- Presence values available: 0, 3, 5, 8, 9.
- Depth grid depends on Presence; see `captures/manifest.json`.
- NAM file version 0.7.0; architecture SlimmableContainer; sample rate 48 kHz.
- Each container has two WaveNet submodels.
- Inspected model channel configuration is one input and one output. The filename suffix `_S` is not interpreted as stereo.

## Not yet implemented or verified

- Official NeuralAmpModelerCore dependency is not in this repository.
- No NAM file has yet been loaded by the Core library in this build environment.
- No audio has been rendered through the capture models.
- Parameter controls are present only as a UI scaffold; they are not connected to a real model loader.
- Capture folder selection and scanning are preliminary and need platform testing.
- State currently stores the selected folder only; capture choice/favourites/MIDI program state are not implemented.
- No audio-thread-safe model staging or crossfade is implemented.
- Sample-rate conversion and reported latency are not implemented.
- Windows build and REAPER load/record/playback tests have not been run.

The current processBlock deliberately clears audio. This is safer and more honest than substituting a fake amplifier response for NAM inference.
