# Third-party notices

This project does not vendor third-party source code in the repository.

## JUCE

JUCE is fetched at build time (8.0.12) and is available under AGPLv3 or a commercial licence. This project uses the AGPLv3 option. Review the exact version's licence and retain its notices when distributing builds:
https://github.com/juce-framework/JUCE

## NeuralAmpModelerCore

The official NAM inference engine is fetched at build time (v0.6.2). It is MIT-licensed; preserve the upstream copyright and licence notice:
https://github.com/sdatkinson/NeuralAmpModelerCore

## AudioDSPTools / iPlug2-origin resampler code

The sample-rate adapter includes the official AudioDSPTools `ResamplingContainer` header from the pinned NAM Core submodule. Its implementation originated in iPlug2 and includes the iPlug2 permissive licence terms; its Lanczos dependency also includes the Surge Team's permissive GPL3 exception notice. The project supplies a tiny constants shim for the two iPlug constants referenced by these headers; it does not embed the iPlug framework. Preserve upstream notices, do not misrepresent origin, and mark alterations:
https://github.com/sdatkinson/AudioDSPTools

## Transitive dependencies

NeuralAmpModelerCore pins Eigen as a Git submodule and includes nlohmann/json headers. Their licence files are present in their respective upstream repositories. The build fetches these dependencies rather than copying their code into this repository.

The supplied NAM capture archive is not part of this repository. Its creator and distributor retain all rights and terms applying to those files.
