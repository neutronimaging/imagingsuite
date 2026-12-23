GUI components developed for the applications in the imaging suite

- Graphics display
- Module chain configuration
- Etc.

## Frozen: library changes go to NIGUILib

`QtAddons`, `QtImaging`, `QtModuleConfigure` and `ReaderGUI` are developed in
[NIGUILib](https://github.com/neutronimaging/NIGUILib). imagingsuite takes them from its Conan package (roadmap
#P2, see the main README). `GUI/qt` is the fallback copy; it is removed after one release with the package. Nothing is ported back: NIGUILib has
changed since the import. The workflow *GUI freeze* (`GUI/qt/check_freeze.sh`) fails if the library sources change.
