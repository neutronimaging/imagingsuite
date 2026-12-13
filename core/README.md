Core components that are common among the applications in the imaging suite.

## Frozen: library changes go to NICoreLib

The core libraries are developed in [NICoreLib](https://github.com/neutronimaging/NICoreLib). `core/` is a frozen
copy that imagingsuite builds until it links NICoreLib's Conan package instead (roadmap #P1); then `core/` is removed.

`core/` currently matches NICoreLib **4.6.1** (tag `v4.6.1`, commit `d1834c4` in `core/NICORELIB_REF`).

- Fix or change library code in NICoreLib first.
- After the NICoreLib pull request is merged, port it here: copy the changed files from NICoreLib and set
  `core/NICORELIB_REF` to the NICoreLib commit they come from.
- The workflow *core freeze* (`.github/workflows/core-freeze.yml`) runs `core/check_freeze.sh` on every change to
  `core/`. It fails if `kipl/`, `algorithms/` or `modules/` differ from NICoreLib at `core/NICORELIB_REF`.
- Not compared: the `UnitTests/` folders (Qt Test here, GoogleTest in NICoreLib), the `CMakeLists.txt` files (the
  builds differ) and dotfiles. Changes to these can still be made here.

Run the check locally with a NICoreLib checkout at that commit:

```bash
git -C ../NICoreLib fetch && git -C ../NICoreLib checkout "$(cat core/NICORELIB_REF)"
bash core/check_freeze.sh core ../NICoreLib
```
