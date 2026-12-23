# Windows build recipe

Use `profiles\windows_msvc_17_release` with Visual Studio 2022 and `profiles\windows_msvc_18_release` with Visual Studio 2026 (used by CI on `windows-2025`).

First run `conan config install conan-config` once: it adds the Cloudsmith remotes with the NICoreLib and NIGUILib packages (see README.md). With Visual Studio 2026 it is also needed for the dependencies: its compatibility plugin lets Conan use ConanCenter's Visual Studio 2022 binaries (ConanCenter has none for 2026), so the dependencies are downloaded instead of built from source.

```bash
pip install --upgrade conan
conan build . --profile:all profiles\windows_msvc_17_release 
cd ../build-imagingsuite/bin/Release
%QTPATH%/bin/windeployqt muhrec.exe
%QTPATH%/bin/windeployqt imageviewer.exe
"C:\Program Files\7-Zip\7z.exe" a ../../../MuhRec-Windows.zip "./*" -xr!t*.exe -xr!muhreccli.exe -xr!verticalslicer.exe -xr!Testing
```