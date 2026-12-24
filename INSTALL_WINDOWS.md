# Windows / REAPER installation

> This project is still under development. Do not install a build as a production amp plug-in until Windows CI passes and the NAM load/render tests are completed.

1. Build the project using [BUILDING.md](BUILDING.md).
2. Copy the resulting `.vst3` bundle into `C:\Program Files\Common Files\VST3` (administrator rights may be required), or your per-user VST3 folder.
3. Restart REAPER.
4. Open **Options → Preferences → Plug-ins → VST** and run a rescan if REAPER does not discover the new plug-in.
5. Insert **SLAMMIN MARSHALL SLP Capture Selector** on a mono or stereo track.
6. Choose the folder containing the extracted `.nam` files.

Do not point the selector at the ZIP archive. Extract the captures first. The project does not redistribute the capture archive.

If the plug-in is not listed, confirm that the bundle is in the correct VST3 directory and that the architecture is x64.
