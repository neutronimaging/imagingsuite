#!/usr/bin/env python3
"""Checks that a product contains the licence texts of the third-party libraries it ships (licences/README.md).

Usage: check_licences.py <installation folder | .app | wheel>

Every folder "licenses" with a THIRD_PARTY.md is one product; on macOS each .app has its own. Fails if there is none, if
the licence of a shared library is missing or if a library is not in the table below. Needs only the standard library."""

import pathlib
import re
import sys
import tempfile
import zipfile

OWN = "own"  # imagingsuite, NICoreLib, NIGUILib: GPL-3.0-only
SYSTEM = "redistributable"  # parts of Windows and Visual C++ without a licence text to include

# Name of the library without "lib", version and extension (lower case) -> folder in "licenses"
LIBRARIES = [
    (r"kipl|moduleconfig|readerconfig|imagingalgorithms|advancedfilters|imagingqaalgorithms", OWN),
    (r"qtaddons|qtimaging|qtmoduleconfigure|readergui", OWN),
    (r"reconframework|reconalgorithms|stdbackprojectors|(stdpreproc|inspector)modules(gui)?", OWN),
    (r"advfilters|imgalg|muhrectomo", OWN),
    (r"fdkbackprojectors", "plastimatch"),
    (r"armadillo", "armadillo"),
    (r"cfitsio", "cfitsio"),
    (r"fftw3[fl]?", "fftw"),
    (r"hdf5(_cpp|_hl|_hl_cpp)?", "hdf5"),
    (r"iconv|charset", "libiconv"),
    (r"(turbo)?jpeg", "libjpeg"),
    (r"tiff(xx)?", "libtiff"),
    (r"xml2", "libxml2"),
    (r"openblas", "openblas"),
    (r"lzma", "xz_utils"),
    (r"z|zlib1?", "zlib"),
    (r"icu(uc|data|i18n|in|dt)?", "icu"),
    (r"msvcp140.*|vcruntime140.*|vcomp140|concrt140|d3dcompiler_47|dxcompiler|dxil", SYSTEM),
]
# Shipped, but their licence texts are not collected yet: reported, not a failure
OPEN = {
    r"opengl32sw": "Mesa (MIT), software OpenGL that comes with Qt",
    r"gomp|gcc_s|stdc\+\+|gfortran|quadmath": "GCC runtime (GPL-3.0 with GCC Runtime Library Exception)",
}
LIBRARY_FILE = re.compile(r"^(?P<name>.+?)(\.so(\.[\d.]+)?|\.dylib|\.dll|\.pyd)$", re.IGNORECASE)


def library_name(path):
    """Plain name of a shared library: libtiff.6.dylib, tiff-1a2b3c4d.dll and libtiff-1a2b3c4d.so.6 are all "tiff"."""
    name = LIBRARY_FILE.match(path.name).group("name").lower()
    name = re.sub(r"\.(cpython|cp3|abi3).*$", "", name)  # Python modules
    name = re.sub(r"-[0-9a-f]{8,}$", "", name)  # added by auditwheel and delvewheel
    name = re.sub(r"(\.\d+)+$", "", name)
    return name[3:] if name.startswith("lib") else name


def folder_of(path):
    """Folder in "licenses" for a library, or None if it is unknown."""
    name = library_name(path)
    parts = [p.lower() for p in path.parts]
    if re.match(r"qt6", name) or any(p in ("plugins", "platforms", "styles", "imageformats", "iconengines", "tls",
                                          "generic", "networkinformation") for p in parts[:-1]):
        return "qt"
    if name.startswith("qtuiotouch"):
        return "qt"
    for pattern, folder in LIBRARIES:
        # Windows names may carry a version: icuuc73, libxml2-16, tiff
        if re.fullmatch(rf"(?:{pattern})(?:[-_]?\d+)?", name):
            return folder
    return None


def check(product, licences):
    print(f"Licence texts: {licences.relative_to(product) if licences.is_relative_to(product) else licences}")
    present = {d.name for d in licences.iterdir() if d.is_dir() and any(f.stat().st_size for f in d.rglob("*") if f.is_file())}
    print(f"  {len(present)}: {', '.join(sorted(present))}")
    needed, unknown, not_collected = {}, [], set()
    for path in sorted(product.rglob("*")):
        rel = path.relative_to(product)
        if path.is_dir():
            if path.suffix == ".framework":
                (needed.setdefault("qt", []) if path.name.startswith("Qt") else unknown).append(str(rel))
            continue
        if ".framework" in str(rel) or not LIBRARY_FILE.match(path.name):
            continue
        name = library_name(path)
        gap = [text for pattern, text in OPEN.items() if re.fullmatch(rf"(?:{pattern})(?:[-_]?\d+)?", name)]
        folder = folder_of(rel)
        if gap:
            not_collected.add(f"{path.name}: {gap[0]}")
        elif folder is None:
            unknown.append(str(rel))
        elif folder not in (OWN, SYSTEM):
            needed.setdefault(folder, []).append(path.name)
    if "qt" in needed and not list((licences / "qt").glob("qtbase-*.spdx")):
        needed["qt (list of its parts, sbom)"] = needed["qt"]
    missing = {folder: libs for folder, libs in needed.items() if folder not in present}
    print(f"  needed by the libraries: {', '.join(sorted(needed))}")
    for text in sorted(not_collected):
        print(f"  WARNING: licence text not included: {text}")
    for folder, libs in sorted(missing.items()):
        print(f"  FAIL: no licence text for {folder} ({', '.join(libs[:3])})")
    for name in unknown:
        print(f"  FAIL: unknown library {name}: add it to tools/check_licences.py")
    if not needed:
        print("  FAIL: no third-party libraries found, wrong folder?")
    return bool(needed) and not missing and not unknown


def main():
    target = pathlib.Path(sys.argv[1])
    with tempfile.TemporaryDirectory() as tmp:
        if target.suffix == ".whl":
            print(f"Checking {target.name}")
            with zipfile.ZipFile(target) as wheel:
                wheel.extractall(tmp)
            target = pathlib.Path(tmp)
        apps = [target] if target.suffix == ".app" else sorted(target.glob("*.app"))
        # The installer's own maintenance tool is no product with libraries
        products = [a for a in apps if (a / "Contents" / "Frameworks").is_dir()] or [target]
        ok = True
        for product in products:
            found = [f.parent for f in product.rglob("THIRD_PARTY.md")]
            if len(found) != 1:
                print(f"FAIL: {len(found)} folders with THIRD_PARTY.md in {product}")
                ok = False
                continue
            ok = check(product, found[0]) and ok
    print("PASS: licence texts" if ok else "FAIL: licence texts")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
