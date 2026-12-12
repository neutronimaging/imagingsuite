# Conan compatibility plugin for neutronimaging builds (imagingsuite, NICoreLib).
# Installed into the Conan home with:  conan config install conan-config
#
# It is Conan's default plugin (Conan 2.33/2.34) with one change: MSVC 195 (Visual Studio 2026)
# falls back to binaries built with MSVC 194 and 193 (Visual Studio 2022). ConanCenter has no
# binaries for 195 yet, so without this every dependency is built from source on windows-2025.
# The v14x toolsets of VS 2015-2026 are binary compatible as long as the final link uses the newest
# toolset (here VS 2026); binaries built with /GL (whole-program optimization) are the exception,
# ConanCenter packages do not use it. Remove the 195 entry once Conan's default plugin has it.
#
# Because the generated-file comment is removed, Conan does not overwrite this file: compare it
# with the default plugin (conan config home -> extensions/plugins/compatibility) after Conan updates.

from conan.tools.build import supported_cppstd, supported_cstd
from conan.errors import ConanException


def cppstd_compat(conanfile):
    # It will try to find packages with all the cppstd versions
    extension_properties = getattr(conanfile, "extension_properties", {})
    compiler = conanfile.settings.get_safe("compiler")
    compiler_version = conanfile.settings.get_safe("compiler.version")
    cppstd = conanfile.settings.get_safe("compiler.cppstd")
    if not compiler or not compiler_version:
        return []
    factors = []  # List of list, each sublist is a potential combination
    if cppstd is not None and extension_properties.get("compatibility_cppstd") is not False:
        cppstd_possible_values = supported_cppstd(conanfile)
        if cppstd_possible_values is None:
            conanfile.output.warning(f'No cppstd compatibility defined for compiler "{compiler}"')
        else: # The current cppst must be included in case there is other factor
            factors.append([{"compiler.cppstd": v} for v in cppstd_possible_values])

    cstd = conanfile.settings.get_safe("compiler.cstd")
    if cstd is not None and extension_properties.get("compatibility_cstd") is not False:
        cstd_possible_values = supported_cstd(conanfile)
        if cstd_possible_values is None:
            conanfile.output.warning(f'No cstd compatibility defined for compiler "{compiler}"')
        else:
            factors.append([{"compiler.cstd": v} for v in cstd_possible_values if v != cstd])
    return factors


def compatibility(conanfile):
    # By default, different compiler.cppstd are compatible
    # factors is a list of lists
    factors = cppstd_compat(conanfile)

    # MSVC fallback compatibility: 194->193 (Conan's default) and 195->194, 193 (added, see top)
    compiler = conanfile.settings.get_safe("compiler")
    compiler_version = conanfile.settings.get_safe("compiler.version")
    if compiler == "msvc":
        msvc_fallbacks = {"195": ["194", "193"], "194": ["193"]}.get(compiler_version, [])
        if msvc_fallbacks:
            factors.append([{"compiler.version": v} for v in msvc_fallbacks])

    # Append more factors for your custom compatibility rules here

    # Combine factors to compute all possible configurations
    combinations = _factors_combinations(factors)
    # Final compatibility settings combinations to check
    return [{"settings": [(k, v) for k, v in comb.items()]} for comb in combinations]


def _factors_combinations(factors):
    combinations = []
    for factor in factors:
        if not combinations:
            combinations = factor
            continue
        new_combinations = []
        for comb in combinations:
            for f in factor:
                new_comb = comb.copy()
                new_comb.update(f)
                new_combinations.append(new_comb)
        combinations.extend(new_combinations)
    return combinations
