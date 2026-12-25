from conan import ConanFile
from conan.errors import ConanInvalidConfiguration
from conan.tools.cmake import CMakeToolchain, CMake, cmake_layout, CMakeDeps
from conan.tools.env import VirtualRunEnv
from conan.tools.files import copy
import os
import sys
import shutil
from io import StringIO


class MuhrecRecipe(ConanFile):
    settings = "os", "compiler", "build_type", "arch"
    # nicorelib=True (default): the core libraries come from the NICoreLib package (roadmap #P1); False builds the
    # frozen copy in core/, which has the library code of 4.6.3. Packages: conan-config/remotes.json (Cloudsmith).
    # niguilib=True (default, needs nicorelib=True): the Qt GUI libraries come from the NIGUILib package (roadmap #P2);
    # False builds the frozen copy in GUI/qt. The in-tree fallback needs both options False.
    options = {"nicorelib": [True, False], "niguilib": [True, False]}
    default_options = {"*:shared": True, "nicorelib": True, "niguilib": True}

    def configure(self):
        # Dependency options as in NICoreLib's conanfile.py, so both builds use the same openblas and armadillo
        # binaries (with the nicorelib option a different value is an options conflict, and the prebuilt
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
        if self.options.nicorelib:
            self.requires("nicorelib/[>=4.6.3 <5]")
        if self.options.niguilib:
            if not self.options.nicorelib:
                # niguilib links the kipl of the NICoreLib package; with core/ a program would load two different kipl
                raise ConanInvalidConfiguration('The option niguilib=True (default) needs nicorelib=True; for the in-tree build use '
                                                '-o "&:nicorelib=False" -o "&:niguilib=False"')
            self.requires("niguilib/[>=4.6 <5]")

    def build_requirements(self): # Only used if conanbuild.bat environment is used, such as by "conan build ."
        self.tool_requires("ninja/[1.13.1]")
        self.tool_requires("cmake/[4.1.2]") 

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
        tc.cache_variables["IMAGINGSUITE_USE_NICORELIB"] = bool(self.options.nicorelib)
        tc.cache_variables["IMAGINGSUITE_USE_NIGUILIB"] = bool(self.options.niguilib)
        tc.generate()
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
            if len(dep.cpp_info.bindirs)>0: # Avoid errors when using header-only files such as dirent. Can probably be done neater
                copy(self, "*.dll", dep.cpp_info.bindirs[0], bin_folder)
            if len(dep.cpp_info.libdirs)>0:
                copy(self, "*.so*", dep.cpp_info.libdirs[0], self.lib_folder)
                copy(self, "*.dylib", dep.cpp_info.libdirs[0], self.lib_folder)

        # Copy dynamic libraries from qt
        qtpath = os.environ["QTPATH"]
        Qt_dynamic_library_list = ["Qt6PrintSupport", "Qt6Charts", "Qt6OpenGLWidgets", "Qt6OpenGl", "Qt6Test"]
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
        copy(self, "viewer_icon.svg", os.path.join(self.source_folder, "applications", "imageviewer","resources"), dst)

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()
        if self.settings.os == "Macos":
            copy(self, "*.dylib", self.lib_folder, self.framework_folder_MuhRec, excludes='*cpython*')
            copy(self, "*.dylib", self.lib_folder, self.framework_folder_imageviewer, excludes='*cpython*')
