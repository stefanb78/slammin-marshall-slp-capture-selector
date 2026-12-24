# User guide

## Capture folder

Use **Choose capture folder** to select the extracted folder containing your SLAMMIN' MARSHALL SLP `.nam` files. Use **Rescan** after adding or removing files.

The selector parses the expected capture filename pattern and enables only combinations that exist in the selected folder. It will not silently substitute another capture.

## Controls

- **Master Volume:** UI values 5 and 10. UI value 10 selects files whose filename uses `MV9`.
- **Presence:** integer values 0 through 9; only available values are enabled.
- **Depth:** integer values 0 through 9; availability depends on the selected Presence and actual file inventory.

## Favourites

Use the **Favourite** button to mark or unmark the loaded capture. Favourite filenames are saved in the REAPER project state and restored when the project is reopened.

## Current capture

The bottom line displays the filename associated with the selected capture. The status line reports scanning/loading progress or an error.

## Project state

The plug-in stores the selected folder and selector parameter values in the host project state. REAPER should restore these when reopening the project, provided the captures remain at the same path.

## Offline NAM model test

From a Visual Studio 2022 Developer PowerShell, build and render-test the actual NAM files with:

```powershell
.\build.ps1 -CaptureFolder "C:\Path\To\Extracted\NAM"
```

This uses official NeuralAmpModelerCore to load each `.nam` file, reset and prewarm it, process a short impulse block, and check that the output is finite. The capture archive is not stored in this repository.

## MIDI programs

MIDI Program Change numbers 0–45 map to the capture catalog's sorted entries. This mapping is preliminary and will be documented in more detail after testing in REAPER.

## Current limitations

Favourites, a favourites UI, model load/render validation against all 46 files, and final REAPER verification are not complete in this development build.
