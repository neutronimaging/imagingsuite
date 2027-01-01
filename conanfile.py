from conan import ConanFile
from conan.tools.cmake import CMakeToolchain, CMake, cmake_layout, CMakeDeps
from conan.tools.env import VirtualRunEnv
from conan.errors import ConanException
from conan.tools.files import copy, rmdir, save
import os
import sys
import shutil
from io import StringIO


class MuhrecRecipe(ConanFile):
    settings = "os", "compiler", "build_type", "arch"
    # The core libraries come from the NICoreLib package and the Qt GUI libraries from the NIGUILib package (Cloudsmith,
    # conan-config/remotes.json). gui=False builds without Qt and NIGUILib (Python wheels).
    options = {"gui": [True, False]}
    # gtest static: it is only linked into the test programs and must not get into the installers
    default_options = {"*:shared": True, "gtest/*:shared": False, "gui": True}

    def configure(self):
        # Dependency options as in NICoreLib's conanfile.py, so both builds use the same openblas and armadillo
        # binaries (a different value is an options conflict, and the prebuilt
        # binaries on Cloudsmith nicorelib-release match these options).
        # Without DYNAMIC_ARCH OpenBLAS is tuned to the CPU of the machine that built it; a
        # cached package then crashes with SIGILL on CI runners with an older CPU.
        # Not on Windows: with DYNAMIC_ARCH OpenBLAS uses variable-length arrays
        # (driver/level3/syrk_kernel.c), which MSVC does not compile.
        # macOS arm64: OpenBLAS 0.3.30 with DYNAMIC_ARCH does not link with Apple clang 21 (undefined
        # sgemm_direct_sme1_* in the ARMV9SME kernels); VORTEX (Apple M1) runs on all Apple Silicon.
        if self.settings.os == "Macos" and self.settings.arch == "armv8":
            self.options["openblas"].dynamic_arch = False
            self.options["openblas"].target = "VORTEX"
        elif self.settings.os != "Windows":
            self.options["openblas"].dynamic_arch = True
        # OpenBLAS compiles its non-kernel code (LAPACK, drivers) for TARGET, which defaults to
        # the CPU of the build machine even with DYNAMIC_ARCH. Pin it to an AVX2 baseline so a
        # package built on a newer CPU (e.g. AVX-512) runs on any x86_64 runner (SIGILL otherwise).
        if self.settings.arch == "x86_64":
            self.options["openblas"].target = "HASWELL"
        # No HDF5 in armadillo: nothing in imagingsuite uses armadillo's HDF5 matrix I/O. imagingsuite still
        # requires hdf5 itself (below).
        self.options["armadillo"].use_hdf5 = False

    def requirements(self):
        self.requires("zlib/[1.3.1]")
        self.requires("openblas/[>=0.3.30 <4]")
        self.requires("pybind11/3.0.1")
        #self.requires("pthreads4w/[>2.11.0]")
        self.requires("libxml2/[2.15.0]")
        self.requires("armadillo/[12.6.4]")
        self.requires("libtiff/[4.7.1]")
        self.requires("fftw/[3.3.10]")
        self.requires("cfitsio/[4.6.3]")
        self.requires("hdf5/[1.14.6]")
        self.requires("nlohmann_json/[3.12.0]")
        if self.settings.os == "Windows":
            self.requires("dirent/1.24") # Header files only
        #self.requires("qt/[6.6.1]") Does work but QtCharts is not included
        # Last: declared before the requirements above, Conan reports a conflict on its shared dependencies
        # (zlib/[1.3.1] against zlib/[1.3.1])
        self.requires("nicorelib/[>=4.8.1 <5]")
        if self.options.gui:
            self.requires("niguilib/[>=4.6.2 <5]")

    def build_requirements(self): # Only used if conanbuild.bat environment is used, such as by "conan build ."
        self.tool_requires("ninja/[1.13.1]")
        self.tool_requires("cmake/[4.1.2]") 
        if self.options.gui:
            self.test_requires("gtest/1.17.0") # Unit tests (frameworks/tomography/UnitTests), not built for the wheels

    def layout(self):
        if "QTPATH" not in os.environ:
            self.folders.generators = "."
        else:
            cmake_layout(
                self,
                build_folder="../build-imagingsuite",
                )

    def generate(self):
        deps = CMakeDeps(self)
        deps.generate()
        tc = CMakeToolchain(self, generator="Ninja") #default is None
        tc.cache_variables["BUILD_GUI"] = bool(self.options.gui)
        tc.generate()
        # Also for the Python wheels, which install this folder (CMakeLists.txt)
        licences = os.path.join(self.generators_folder, "licenses")
        self.collect_licences(licences)
        # The rest of generate() is only needed for GUI/desktop builds
        if "QTPATH" not in os.environ:
            return

        ms = VirtualRunEnv(self)
        ms.generate()
        bin_folder = os.path.abspath(os.path.join(self.build_folder, "bin", self.cpp.build.bindir))
        print("bindir is: ", self.cpp.build.bindir)
        self.lib_folder = os.path.abspath(os.path.join(self.build_folder, "lib", self.cpp.build.bindir))
        self.framework_folder_MuhRec = os.path.abspath(os.path.join(self.build_folder, self.cpp.build.bindir, 'MuhRec.app', 'Contents', 'Frameworks'))
        self.framework_folder_imageviewer = os.path.abspath(os.path.join(self.build_folder, self.cpp.build.bindir, 'ImageViewer.app', 'Contents', 'Frameworks'))
        # Copy dynamic libraries from conan
        for dep in self.dependencies.values():
            if dep.ref.name in ("nicorelib", "niguilib"):
                # Only their own libraries: the build folder of a local checkout (`conan editable add`) also holds
                # copies of other libraries, e.g. NIGUILib's of an older NICoreLib.
                for name, component in dep.cpp_info.components.items():
                    if name is None:
                        continue
                    copy(self, f"{name}.dll", component.bindirs[0], bin_folder)
                    copy(self, f"lib{name}.so*", component.libdirs[0], self.lib_folder)
                    copy(self, f"lib{name}.dylib", component.libdirs[0], self.lib_folder)
                continue
            if len(dep.cpp_info.bindirs)>0: # Avoid errors when using header-only files such as dirent. Can probably be done neater
                copy(self, "*.dll", dep.cpp_info.bindirs[0], bin_folder)
            if len(dep.cpp_info.libdirs)>0:
                copy(self, "*.so*", dep.cpp_info.libdirs[0], self.lib_folder)
                copy(self, "*.dylib", dep.cpp_info.libdirs[0], self.lib_folder)

        # Copy dynamic libraries from qt
        qtpath = os.environ["QTPATH"]
        Qt_dynamic_library_list = ["Qt6PrintSupport", "Qt6Charts", "Qt6OpenGLWidgets", "Qt6OpenGl"]
        Qt_linux_library_list = ["Qt6Core","Qt6Gui","Qt6Widgets","Qt6DBus","Qt6XcbQpa","icui18n","icudata","icuuc"]
        for library in Qt_dynamic_library_list:
            copy(self, library+".dll", os.path.join(qtpath, "bin"), bin_folder)
            #copy(self, library+".dylib", os.path.join(qtpath, "bin"), bin_folder)
            copy(self, "lib"+library+".so*", os.path.join(qtpath, "lib"), self.lib_folder)
        if self.settings.os == "Linux":
            for library in Qt_linux_library_list:
                copy(self, "lib"+library+".so*", os.path.join(qtpath, "lib"), self.lib_folder)
            copy(self, "libqxcb.so", os.path.join(qtpath, "plugins", "platforms"), os.path.join(bin_folder, "platforms"))
            # offscreen: MuhRec -f without a display (servers, CI smoke test with QT_QPA_PLATFORM=offscreen)
            copy(self, "libqoffscreen.so", os.path.join(qtpath, "plugins", "platforms"), os.path.join(bin_folder, "platforms"))
        
        if self.settings.os == "Windows":
            dst = os.path.join(bin_folder,"resources")
        elif self.settings.os == "Linux":
            dst = os.path.join(bin_folder,"..","resources")
        else:
            dst = os.path.join(self.framework_folder_MuhRec,"..",'Resources')
            if self.settings.arch == "armv8":
                sse2neon_dir = StringIO()
                self.run("brew --prefix sse2neon", stdout=sse2neon_dir)
                sse2neon = sse2neon_dir.getvalue().strip()
                copy(self, 'sse2neon/sse2neon.h', os.path.join(sse2neon, "include"), self.lib_folder)
        shutil.copytree(
            os.path.join(self.source_folder,"applications","muhrec","Resources"), 
            dst,
            dirs_exist_ok=True,
            )
        # Licence texts of the software in the installers (licences/README.md)
        licence_folders = [os.path.join(dst, "licenses")]
        if self.settings.os == "Macos":
            licence_folders.append(os.path.join(self.framework_folder_imageviewer, "..", "Resources", "licenses"))
        for folder in licence_folders:
            rmdir(self, folder)
            shutil.copytree(licences, folder)
        copy(self, "viewer_icon.svg", os.path.join(self.source_folder, "applications", "imageviewer","resources"), dst)

    def collect_licences(self, folder):
        """Licence texts of the third-party software in the installers and wheels, one subfolder each, and an overview
        (THIRD_PARTY.md). See licences/README.md; tools/check_licences.py compares them with the shipped libraries."""
        rmdir(self, folder)
        rows = []
        for require, dep in self.dependencies.host.items():
            if require.test: # gtest, only in the test programs
                continue
            name = dep.ref.name
            licence = dep.license or "see folder"
            if not isinstance(licence, str):
                licence = ", ".join(licence)
            source = os.path.join(dep.package_folder, "licenses")
            if not os.path.isdir(source) or not os.listdir(source):
                if name not in ("nicorelib", "niguilib"):
                    raise ConanException(f"The package {dep.ref} has no licence texts (licences/README.md)")
                # A local checkout (conan editable add): the same licence as imagingsuite
                source = None
                copy(self, "LICENSE", self.source_folder, os.path.join(folder, name))
            if source:
                shutil.copytree(source, os.path.join(folder, name))
            rows.append((name, str(dep.ref.version), licence, dep.homepage or dep.url or ""))

        fdk = os.path.join(self.source_folder, "frameworks", "tomography", "Backprojectors", "FDKBackProjectors")
        copy(self, "LICENSE.TXT", fdk, os.path.join(folder, "plastimatch"))
        rows.append(("plastimatch", "", "Plastimatch Software License 1.0", "https://plastimatch.org"))

        if self.options.gui:
            texts = os.path.join(self.source_folder, "licences")
            shutil.copytree(os.path.join(texts, "qt"), os.path.join(folder, "qt"))
            shutil.copy(os.path.join(self.source_folder, "LICENSE"), os.path.join(folder, "qt", "GPL-3.0.txt"))
            sbom = os.path.join(os.environ.get("QTPATH", ""), "sbom")
            for module in ("qtbase", "qtsvg", "qtcharts"):
                if not copy(self, f"{module}-*.spdx", sbom, os.path.join(folder, "qt"), excludes="*.source.spdx"):
                    self.output.warning(f"No list of the parts of {module} in {sbom}: do not distribute this build")
            rows.append(("qt", "", "LGPL-3.0-only; Qt Charts: GPL-3.0-only", "https://www.qt.io"))
            if self.settings.os != "Macos":
                shutil.copytree(os.path.join(texts, "icu"), os.path.join(folder, "icu"))
                rows.append(("icu", "", "Unicode-3.0", "https://icu.unicode.org"))
            if self.settings.os == "Windows":
                # opengl32sw.dll of Qt's Windows package (opengl32sw-64-mesa_11_2_2)
                shutil.copytree(os.path.join(texts, "mesa"), os.path.join(folder, "mesa"))
                rows.append(("mesa", "11.2.2", "MIT", "https://www.mesa3d.org"))

        text = "# Third-party software\n\n"
        text += "MuhRec and pymuhrec are free software (GPL-3.0-only, https://github.com/neutronimaging/imagingsuite).\n"
        text += "They contain or were built with the software below. The licence texts are in the folder of the same name.\n\n"
        text += "| Name | Version | Licence | Home page |\n|---|---|---|---|\n"
        for row in sorted(rows):
            text += "| " + " | ".join(row) + " |\n"
        text += "\nThe FDK back-projectors are a modified version of code from Plastimatch.\n"
        save(self, os.path.join(folder, "THIRD_PARTY.md"), text)

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()
        if self.settings.os == "Macos":
            copy(self, "*.dylib", self.lib_folder, self.framework_folder_MuhRec, excludes='*cpython*')
            copy(self, "*.dylib", self.lib_folder, self.framework_folder_imageviewer, excludes='*cpython*')
