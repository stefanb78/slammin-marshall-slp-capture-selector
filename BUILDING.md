# Building on Windows

## Requirements

- Windows 10/11 x64.
- Visual Studio 2022 with the Desktop development with C++ workload.
- CMake 3.24 or newer.
- Git available on PATH.
- Network access to GitHub for JUCE, NeuralAmpModelerCore and its submodules.

## Build

Open **Developer PowerShell for VS 2022**, clone the repository, then run:

```powershell
git clone https://github.com/stefanb78/slammin-marshall-slp-capture-selector.git
cd slammin-marshall-slp-capture-selector
.\build.ps1
```

CMake fetches JUCE 8.0.12 and NeuralAmpModelerCore v0.6.2. It compiles the plug-in and runs the capture catalog unit test.

To install into the common system VST3 folder (from an elevated PowerShell):

```powershell
.\build.ps1 -Install
```

The generated `.vst3` bundle is also retained below the `build` folder.

## Build limitations

A successful compile alone does not establish model correctness or real-time safety. The supplied NAM archive still needs loading and render tests against the compiled official Core integration, plus REAPER validation. Treat this as a development build until those checks pass.
