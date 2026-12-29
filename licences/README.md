# Licences of the third-party software

imagingsuite is GPL-3.0-only (`LICENSE`). The installers and the Python wheels also contain software of others, and
their licence texts have to be shipped with it.

`conanfile.py` (`collect_licences`) collects them in every build into one folder `licenses` with an overview,
`THIRD_PARTY.md`:

- Conan packages: the `licenses` folder of each package. The build stops if a package has none.
- Plastimatch: `frameworks/tomography/Backprojectors/FDKBackProjectors/LICENSE.TXT` (the FDK back-projectors are adapted
  from it). Its licence must accompany every copy, also of the programs, and the user documentation.
- Qt (not for the wheels): the texts in `licences/qt`, the GPL and Qt's own lists of its parts (SPDX files with the
  copyright notices and licence names, from the `sbom` folder of the Qt installation).
- ICU (comes with Qt on Linux and Windows): `licences/icu`.
- Mesa (`opengl32sw.dll`, software OpenGL that comes with Qt on Windows): `licences/mesa/license.html`, the unmodified
  licence page of Mesa 11.2.2, the version in Qt 6.10.3 (`opengl32sw-64-mesa_11_2_2`). Compare it when Qt is updated.

| Product | Folder |
|---|---|
| macOS | `MuhRec.app/Contents/Resources/licenses`, the same in `ImageViewer.app` |
| Windows, Linux | `resources/licenses` |
| Python wheel | `pymuhrec-<version>.dist-info/licenses/third-party` |

`tools/check_licences.py <folder or wheel>` compares the shared libraries in a product with that folder and fails if a
licence is missing or if it does not know a library. The installer smoke test and `scripts/repair_wheel.py` run it. For a
new dependency add its library names to the table in that script.
