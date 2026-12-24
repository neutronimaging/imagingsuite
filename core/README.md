Core components that are common among the applications in the imaging suite.

## Frozen: library changes go to NICoreLib

The core libraries are developed in [NICoreLib](https://github.com/neutronimaging/NICoreLib). imagingsuite
takes them from its Conan package (roadmap #P1, see the main README). `core/` is a frozen copy, built as a fallback;
it is removed after one release with the package. The sources of the Python modules `imgalg` and `advfilters`
(`algorithms/pyimgalg`, `algorithms/pyadvancedfilters`) are always built from here and need a new place first.

`core/` currently matches NICoreLib master `a4c2f57` (in `core/NICORELIB_REF`), whose library sources are those of
**4.6.2** and 4.6.1; the commits since only change tests and documentation.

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
