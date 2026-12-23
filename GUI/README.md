GUI components developed for the applications in the imaging suite

- Graphics display
- Module chain configuration
- Etc.

## Frozen: library changes go to NIGUILib

`QtAddons`, `QtImaging`, `QtModuleConfigure` and `ReaderGUI` are developed in
[NIGUILib](https://github.com/neutronimaging/NIGUILib). `GUI/qt` is the copy imagingsuite builds until it uses the
NIGUILib Conan package (roadmap #P2, see the main README); then it is removed. Nothing is ported back: NIGUILib has
changed since the import. The workflow *GUI freeze* (`GUI/qt/check_freeze.sh`) fails if the library sources change.
