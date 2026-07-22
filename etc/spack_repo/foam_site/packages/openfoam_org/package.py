# Copyright Spack Project Developers. See COPYRIGHT file for details.
#
# SPDX-License-Identifier: (Apache-2.0 OR MIT)

#
# Original Author: Mark Olesen <mark.olesen@esi-group.com>
#
# Legal Notice
# ------------
# OPENFOAM is a trademark owned by OpenCFD Ltd
# (producer and distributor of the OpenFOAM software via www.openfoam.com).
# The trademark information must remain visible and unadulterated in this
# file and via the "spack info" and comply with the term set by
# http://openfoam.com/legal/trademark-policy.php
#
# This file is not part of OpenFOAM, nor does it constitute a component of an
# OpenFOAM distribution.
#
##############################################################################
#
# Notes
# - The openfoam-org package is a modified version of the openfoam package.
#   If changes are needed here, consider if they should also be applied there.
#
# - mpi handling: WM_MPLIB=OPENMPI and populate etc/config.sh/mpi (overriding
#   its own ThirdParty auto-detection) with MPI_ARCH_PATH from spack.
#
# - Building with boost/cgal is not included, since some of the logic is not
#   entirely clear and thus untested.
# - Resolution of flex, zlib needs more attention (within OpenFOAM)
#
# Known issues
# - Combining +zoltan with +int64 has not been tested, but probably won't work.
# - Combining +mgridgen with +int64 or +float32 probably won't work.
#
##############################################################################
import glob
import os
import re

from spack.package import *
from spack_repo.builtin.build_systems.generic import Package
from spack_repo.builtin.packages.openfoam.package import (
    OpenfoamArch,
    add_extra_files,
    foam_add_lib,
    foam_add_path,
    rewrite_environ_files,
    write_environ,
)


class OpenfoamOrg(Package):
    """OpenFOAM is a GPL-opensource C++ CFD-toolbox.
    The openfoam.org release is managed by the OpenFOAM Foundation Ltd as
    a licensee of the OPENFOAM trademark.
    This offering is not approved or endorsed by OpenCFD Ltd,
    producer and distributor of the OpenFOAM software via www.openfoam.com,
    and owner of the OPENFOAM trademark.
    """

    maintainers("kjrstory")
    homepage = "https://www.openfoam.org/"
    baseurl = "https://github.com/OpenFOAM"
    url = "https://github.com/OpenFOAM/OpenFOAM-6/archive/version-6.tar.gz"
    git = "https://github.com/OpenFOAM/OpenFOAM-dev.git"

    license("GPL-3.0-or-later")

    version("develop", branch="master")
    version("14", sha256="f9eaa89b1f1986ff8b7ce04cf5aaf11ceeeb05bd0c4e4fc3d4bfd199d56f82e9")
    version("13", sha256="9969d7f09411d72450855f855f2f37760ff147e3f137fd7063ce6bc26d629632")
    version("12", sha256="e59fad54c62e64f1bb89dbaebe5f99a76dc0a6a91d9aad86042a7c4cef6d0744")
    version("11", sha256="ebc0f86ead699abba61290ba8aac5b730aa93256e675d1d93a5d5f116d51e0c0")
    version("10", sha256="59d712ba798ca44b989b6ac50bcb7c534eeccb82bcf961e10ec19fc8d84000cf")
    version("9", sha256="0c48fb56e2fbb4dd534112811364d3b2dc12106e670a6486b361e4f864b435ee")
    version("8", sha256="94ba11cbaaa12fbb5b356e01758df403ac8832d69da309a5d79f76f42eb008fc")
    version("7", sha256="12389cf092dc032372617785822a597aee434a50a62db2a520ab35ba5a7548b5")
    version("6", sha256="32a6af4120e691ca2df29c5b9bd7bc7a3e11208947f9bccf6087cfff5492f025")
    version("5.0", sha256="9057d6a8bb9fa18802881feba215215699065e0b3c5cdd0c0e84cb29c9916c89")
    version("4.1", sha256="2de18de64e7abdb1b649ad8e9d2d58b77a2b188fb5bcb6f7c2a038282081fd31")
    version("2.4.0", sha256="9529aa7441b64210c400c019dcb2e0410fcfd62a6f62d23b6c5994c4753c4465")
    version(
        "2.3.1",
        sha256="2bbcf4d5932397c2087a9b6d7eeee6d2b1350c8ea4f455415f05e7cd94d9e5ba",
        url="http://downloads.sourceforge.net/foam/OpenFOAM-2.3.1.tgz",
    )

    variant("int64", default=False, description="Compile with 64-bit label")
    variant(
        "source", default=True, description="Install library/application sources and tutorials",
    )
    variant("metis", default=False, description="With metis decomposition")
    variant("scotch", default=True, description="With scotch/ptscotch decomposition")
    variant("zoltan", default=False, description="Enable Zoltan renumbering and decomposition")
    variant(
        "paraview",
        default=False,
        description="Build ParaView post-processing plugins and reader modules",
    )
    variant(
        "precision",
        default="dp",
        description="Precision option",
        values=("sp", "dp", conditional("lp", when="@6:")),
        multi=False,
    )

    depends_on("c", type="build")  # generated
    depends_on("cxx", type="build")  # generated

    depends_on("mpi")
    depends_on("zlib-api")
    depends_on("flex")
    depends_on("cmake", type="build")
    depends_on("json-c")
    depends_on("libyaml")
    # Still require libreadline.so.8 as of openfoam-org@12
    depends_on("readline")

    # Require scotch with ptscotch - corresponds to standard OpenFOAM setup
    depends_on("scotch~metis+mpi~int64", when="+scotch~int64")
    depends_on("scotch~metis+mpi+int64", when="+scotch+int64")
    depends_on("zoltan+shared+parmetis", when="+zoltan")

    depends_on("metis@5:", when="+metis")
    depends_on("metis+int64", when="+metis+int64")

    depends_on("paraview@6:", when="+paraview")

    conflicts("%aocc@:", msg="OpenFOAM does not support AOCC compilers yet")

    # General patches - foamEtcFile as per openfoam.com (robuster)
    common = ["spack-Allwmake", "README-spack"]
    assets = ["bin/foamEtcFile"]

    # Version-specific patches
    patch(
        "https://github.com/OpenFOAM/OpenFOAM-13/compare/version-13..20260624?full_index=1",
        sha256="e4052ea4228daafcfcf0e9bee6ccf8884d64086a23069ca20b80a1f137aeb02d",
        when="@13",
    )
    patch(
        "https://github.com/OpenFOAM/OpenFOAM-12/compare/version-12..20250206?full_index=1",
        sha256="63ef2ee165d0d020b967caee8716f2a21d81f76507864002ed3c35576738213c",
        when="@12",
    )
    patch(
        "https://github.com/OpenFOAM/OpenFOAM-11/compare/version-11..20240704?full_index=1",
        sha256="cbbb4abc5dbb41731efb041a491f837d235f71159d980ff0b053987c5f64ea01",
        when="@11",
    )
    patch(
        "https://github.com/OpenFOAM/OpenFOAM-10/compare/version-10..20230119?full_index=1",
        sha256="4b8140dd2209ffff61e6704894f0e4968beabe71e4fb7b302d5f6ae2883bc861",
        when="@10",
    )
    patch(
        "https://github.com/OpenFOAM/OpenFOAM-9/compare/version-9..20220602?full_index=1",
        sha256="6e1cb772546ee500d0c32728f41c9ca0ab19e7a5770d25aa0bd7bd57661200c2",
        when="@9",
    )
    patch(
        "https://github.com/OpenFOAM/OpenFOAM-8/compare/version-8..20210316?full_index=1",
        sha256="eb7aced0f86971cabd636b098bb7d3890c2e954841c388bcda6a36eb72a48356",
        when="@8",
    )
    patch(
        "https://github.com/OpenFOAM/OpenFOAM-7/commit/ef33cf38ac9b811072a8970c71fbda35a90f6641.patch?full_index=1",
        sha256="05d17e17f94e6fe8188a9c0b91ed34c9b62259414589d908c152a4c40fe6b7e2",
        when="@7",
    )
    patch("https://raw.githubusercontent.com/spack/spack-packages/v2026.03.0/repos/spack_repo/builtin/packages/openfoam_org/50-etc.patch", sha256="58a74d510f82a573cedbe2d3046c5c51f74b8ce92a558a105301f57a23039b59", when="@5.0")
    patch("https://raw.githubusercontent.com/spack/spack-packages/v2026.03.0/repos/spack_repo/builtin/packages/openfoam_org/41-etc.patch", sha256="97b58adc7bce782175f2c041b786a82db15c507ae2ffaaf1740e75e3c81b60b0", when="@4.1")
    patch("https://raw.githubusercontent.com/spack/spack-packages/v2026.03.0/repos/spack_repo/builtin/packages/openfoam_org/41-site.patch", sha256="ecfa93afa8900f583a23c179db7cf0dc066828a9fd872e061164f21301c2a222", when="@4.1:")
    patch("https://raw.githubusercontent.com/spack/spack-packages/v2026.03.0/repos/spack_repo/builtin/packages/openfoam_org/240-etc.patch", sha256="c37c31294ad1d729af0af882d9192bffe6b0386cd14d9256a1cd5ca655422223", when="@:2.4.0")
    patch("https://raw.githubusercontent.com/spack/spack-packages/v2026.03.0/repos/spack_repo/builtin/packages/openfoam_org/isnan.patch", sha256="bf50db05c93448d3524857ffde98af2c9a15f49508b5fc04f35814f219348ca2", when="@:2.4.0")
    # Add support for SYSTEMMPI
    patch(
        "https://github.com/OpenFOAM/OpenFOAM-2.3.x/commit/ae9a670c99472787f3a5446ac2b522bf3519b796.patch?full_index=1",
        sha256="7e843fa2533d12f392d9d5389daa6f08ef68a8d329438b53e7aa204bc710bf57",
        when="@:2.3.1",
    )

    # The openfoam architecture, compiler information etc
    _foam_arch = None

    # Content for etc/prefs.{csh,sh}
    etc_prefs = {}  # type: Dict[str, str]

    # Content for etc/config.{csh,sh}/ files
    etc_config = {}  # type: Dict[str, str]

    phases = ["configure", "build", "install"]
    build_script = "./spack-Allwmake"  # <- Added by patch() method.

    #
    # - End of definitions / setup -
    #

    # Some user config settings

    def url_for_version(self, version):
        """If the version number is 5.0 or lower, the returned URL includes
        the ".x" suffix in the OpenFOAM directory name to reflect
        the old directory naming convention for these versions.

        """
        if version == Version("2.3.1"):
            return "http://downloads.sourceforge.net/foam/OpenFOAM-2.3.1.tgz"
        if version <= Version("5.0"):
            version_prefix = str(version.up_to(-1)) + ".x"
        else:
            version_prefix = version

        url = f"https://github.com/OpenFOAM/OpenFOAM-{version_prefix}/archive/version-{version}.tar.gz"
        return url

    @property
    def config(self):
        settings = {
            # Use OPENMPI since openfoam-org doesn't have USERMPI; the
            # ThirdParty auto-detection is overridden in configure() by
            # writing MPI_ARCH_PATH directly into etc/config.sh/mpi
            "mplib": "OPENMPI",
            # Add links into bin/, lib/ (eg, for other applications)
            "link": False,
        }
        # OpenFOAM v2.4 and earlier lacks WM_LABEL_OPTION
        if self.spec.satisfies("@:2.4"):
            settings["label-size"] = False
        return settings

    def setup_run_environment(self, env: EnvironmentModifications) -> None:
        bashrc = self.prefix.etc.bashrc
        try:
            env.extend(EnvironmentModifications.from_sourcing_file(bashrc, clean=True))
        except Exception as e:
            msg = "unexpected error when sourcing OpenFOAM bashrc [{0}]"
            tty.warn(msg.format(str(e)))

    def setup_dependent_build_environment(
        self, env: EnvironmentModifications, dependent_spec: Spec,
    ) -> None:
        """Location of the OpenFOAM project directory.
        This is identical to the WM_PROJECT_DIR value, but we avoid that
        variable since it would mask the normal OpenFOAM cleanup of
        previous versions.
        """
        env.set("FOAM_PROJECT_DIR", self.projectdir)

    def setup_dependent_run_environment(
        self, env: EnvironmentModifications, dependent_spec: Spec,
    ) -> None:
        """Location of the OpenFOAM project directory.
        This is identical to the WM_PROJECT_DIR value, but we avoid that
        variable since it would mask the normal OpenFOAM cleanup of
        previous versions.
        """
        env.set("FOAM_PROJECT_DIR", self.projectdir)

    @property
    def projectdir(self):
        """Absolute location of project directory: WM_PROJECT_DIR/"""
        return self.prefix  # <- install directly under prefix

    @property
    def foam_arch(self):
        if not self._foam_arch:
            self._foam_arch = OpenfoamOrgArch(self.spec, **self.config)
        return self._foam_arch

    @property
    def archbin(self):
        """Relative location of architecture-specific executables"""
        return join_path("platforms", self.foam_arch, "bin")

    @property
    def archlib(self):
        """Relative location of architecture-specific libraries"""
        return join_path("platforms", self.foam_arch, "lib")

    def rename_source(self):
        """This is fairly horrible.
        The github tarfiles have weird names that do not correspond to the
        canonical name. We need to rename these, but leave a symlink for
        spack to work with.
        """
        # Note that this particular OpenFOAM requires absolute directories
        # to build correctly!
        parent = os.path.dirname(self.stage.source_path)
        original = os.path.basename(self.stage.source_path)

        # Grep for WM_PROJECT_VERSION in etc/bashrc
        #   e.g. "export WM_PROJECT_VERSION=5.x"
        #
        # note: WM_PROJECT is assumed to be OpenFOAM and the project folder is assumed to
        #       be "OpenFOAM-${WM_PROJECT_VERSION}"
        target = None
        with open(join_path(self.stage.source_path, "etc/bashrc")) as bashrc_file:
            import re

            for line in bashrc_file:
                m = re.match("export WM_PROJECT_VERSION=(.*)", line)
                if m:
                    target = f"OpenFOAM-{m.group(1)}"
                    break
        if target is None:
            raise InstallError("Failed to infer projet directory name from build script.")

        with working_dir(parent):
            if original != target and not os.path.lexists(target):
                os.rename(original, target)
                symlink(target, original)
                tty.info(f"renamed {original} -> {target}")

    def patch(self):
        """Adjust OpenFOAM build for spack.
        Where needed, apply filter as an alternative to normal patching.
        """
        self.rename_source()
        add_extra_files(self, self.common, self.assets)

        # Avoid WM_PROJECT_INST_DIR for ThirdParty, site or jobControl.
        # Use openfoam-site.patch to handle jobControl, site.
        #
        # Filtering: bashrc, cshrc (using a patch is less flexible)
        edits = {
            "WM_THIRD_PARTY_DIR": r"$WM_PROJECT_DIR/ThirdParty #SPACK: No separate third-party",
            "WM_VERSION": str(self.version),
            "FOAMY_HEX_MESH": "",
            # Explicitly disable ThirdParty library lookups
            "SCOTCH_TYPE": "ThirdParty" if "+scotch" in self.spec else "none",
            "METIS_TYPE": "ThirdParty" if "+metis" in self.spec else "none",
            # zoltan pulls in parmetis as its own dependency
            "PARMETIS_TYPE": "ThirdParty" if "+zoltan" in self.spec else "none",
            "ZOLTAN_TYPE": "ThirdParty" if "+zoltan" in self.spec else "none",
        }

        rewrite_environ_files(
            edits, posix=join_path("etc", "bashrc"), cshell=join_path("etc", "cshrc"),
        )
        if self.spec.satisfies("@10:") and "+zoltan" in self.spec:
            filter_file("libzoltan.a", "libzoltan.so", join_path("src", "renumber", "Allwmake"))
            filter_file(
                "libzoltan.a",
                "libzoltan.so",
                join_path("src", "parallel", "decompose", "Allwmake"),
            )

        # scotch@7: (cmake build) installs into lib64, not lib
        if "+scotch" in self.spec and self.spec.satisfies("^scotch@7:"):
            for component in ("scotch", "ptscotch"):
                filter_file(
                    r"-L\$\(SCOTCH_ARCH_PATH\)/lib\b",
                    "-L$(SCOTCH_ARCH_PATH)/lib64",
                    join_path("src", "parallel", "decompose", component, "Make", "options"),
                )

    def configure(self, spec, prefix):
        """Make adjustments to the OpenFOAM configuration files in their various
        locations: etc/bashrc, etc/config.sh/FEATURE and customizations that
        don't properly fit get placed in the etc/prefs.sh file (similiarly for
        csh).
        """
        # Filtering bashrc, cshrc
        edits = {}
        edits.update(self.foam_arch.foam_dict())
        rewrite_environ_files(  # Adjust etc/bashrc and etc/cshrc
            edits, posix=join_path("etc", "bashrc"), cshell=join_path("etc", "cshrc"),
        )

        # Content for etc/prefs.{csh,sh}
        self.etc_prefs = {}

        # Content for etc/config.{csh,sh}/ files
        self.etc_config = {
            "CGAL": {},
            # WM_MPLIB=OPENMPI: point straight at the spack-provided MPI,
            # bypassing config.sh/mpi's own ThirdParty auto-detection.
            # MPI_BUFFER_SIZE is required directly by UPstream::init() at
            # runtime (independent of WM_MPLIB) - the pristine config.sh/mpi
            # normally sets this as a fallback default; replicate that here
            # since this file replaces it wholesale.
            "mpi": {
                "MPI_ARCH_PATH": spec["mpi"].prefix,
                "FOAM_MPI": "{0}-{1}".format(spec["mpi"].name, spec["mpi"].version),
                "MPI_BUFFER_SIZE": 20000000,
            },
            "scotch": {},
            "zoltan": {},
            "metis": {},
            "parMetis": {},
            "paraview": [],
            "gperftools": [],  # Currently unused
        }

        if "+scotch" in spec:
            self.etc_config["scotch"] = {
                "SCOTCH_ARCH_PATH": spec["scotch"].prefix,
                # For src/parallel/decompose/Allwmake
                "SCOTCH_VERSION": "scotch-{0}".format(spec["scotch"].version),
            }

        if "+zoltan" in spec:
            if spec.satisfies("@:9"):
                self.etc_prefs["ZOLTAN_ARCH_PATH"] = spec["zoltan"].prefix
                self.etc_prefs["ZOLTAN_VERSION"] = "Zoltan-{0}".format(spec["zoltan"].version)
            else:
                self.etc_config["zoltan"] = {
                    "ZOLTAN_ARCH_PATH": spec["zoltan"].prefix,
                    "ZOLTAN_VERSION": "Zoltan-{0}".format(spec["zoltan"].version),
                }

            self.etc_config["parMetis"] = {
                "PARMETIS_ARCH_PATH": spec["parmetis"].prefix,
                "PARMETIS_INCLUDE_DIR": spec["metis"].prefix.include,
                "PARMETIS_LIB_DIR": spec["parmetis"].prefix.lib,
                "PARMETIS_VERSION": spec["parmetis"].version,
            }

        if "+metis" in spec:
            self.etc_config["metis"] = {"METIS_ARCH_PATH": spec["metis"].prefix}

        if "+paraview" in spec:
            pvmajor = "paraview-{0}".format(spec["paraview"].version.up_to(2))
            self.etc_config["paraview"] = [
                ("ParaView_DIR", spec["paraview"].prefix),
                ("ParaView_VERSION", spec["paraview"].version),
                ("ParaView_INCLUDE_DIR", "${ParaView_DIR}/include/" + pvmajor),
                # PVReaders' Make/options reference -I$(VTK_INCLUDE_DIR); for
                # ParaView 5.7+ the bundled VTK headers live alongside the
                # ParaView headers, so point it at the same directory. Without
                # this the variable is empty and the bare "-I" swallows the
                # following ParaView include path, breaking the reader build.
                ("VTK_INCLUDE_DIR", "${ParaView_INCLUDE_DIR}"),
                ("PV_PLUGIN_PATH", "$FOAM_LIBBIN/" + pvmajor),
                # The CMake-built reader plugins (libPV*Reader_SM.so) carry an
                # RPATH pointing at the now-deleted build stage, so ParaView's
                # dlopen cannot resolve their sibling libPV*Reader_VTK.so and
                # silently fails to load the reader. Put the plugin directory on
                # LD_LIBRARY_PATH so the inter-plugin dependency resolves.
                ("LD_LIBRARY_PATH", foam_add_lib("${PV_PLUGIN_PATH}")),
                ("PATH", foam_add_path("${ParaView_DIR}/bin")),
            ]

        # Write prefs files according to the configuration.
        # Only need prefs.sh for building, but install both for end-users
        if self.etc_prefs:
            write_environ(
                self.etc_prefs,
                posix=join_path("etc", "prefs.sh"),
                cshell=join_path("etc", "prefs.csh"),
            )

        # Adjust components to use SPACK variants
        for component, subdict in self.etc_config.items():
            # Versions up to 3.0 used an etc/config/component.sh naming
            # convention instead of etc/config.sh/component
            if spec.satisfies("@:3.0"):
                write_environ(
                    subdict,
                    posix=join_path("etc", "config", component) + ".sh",
                    cshell=join_path("etc", "config", component) + ".csh",
                )
            else:
                write_environ(
                    subdict,
                    posix=join_path("etc", "config.sh", component),
                    cshell=join_path("etc", "config.csh", component),
                )

    def build(self, spec, prefix):
        """Build using the OpenFOAM Allwmake script, with a wrapper to source
        its environment first.
        Only build if the compiler is known to be supported.
        """
        self.foam_arch.has_rule(self.stage.source_path)
        self.foam_arch.create_rules(self.stage.source_path, self)

        args = []
        if self.parallel:  # Build in parallel? - pass via the environment
            os.environ["WM_NCOMPPROCS"] = str(make_jobs)
        builder = Executable(self.build_script)
        builder(*args)

    def install(self, spec, prefix):
        """Install under the projectdir"""
        mkdirp(self.projectdir)
        projdir = os.path.basename(self.projectdir)
        # Filtering: bashrc, cshrc
        edits = {
            "WM_PROJECT_INST_DIR": os.path.dirname(self.projectdir),
            "WM_PROJECT_DIR": join_path("$WM_PROJECT_INST_DIR", projdir),
        }

        # All top-level files, except spack build info and possibly Allwmake
        if "+source" in spec:
            ignored = re.compile(r"^spack-.*")
        else:
            ignored = re.compile(r"^(Allwmake|spack-).*")

        files = [f for f in glob.glob("*") if os.path.isfile(f) and not ignored.search(f)]
        for f in files:
            install(f, self.projectdir)

        # Having wmake and ~source is actually somewhat pointless...
        # Install 'etc' before 'bin' (for symlinks)
        # META-INFO for 1812 and later (or backported)
        dirs = ["META-INFO", "etc", "bin", "wmake"]
        if "+source" in spec:
            dirs.extend(["applications", "src", "tutorials"])

        for d in dirs:
            if os.path.isdir(d):
                install_tree(d, join_path(self.projectdir, d), symlinks=True)

        dirs = ["platforms"]
        if "+source" in spec:
            dirs.extend(["doc"])

        # Install platforms (and doc) skipping intermediate targets
        relative_ignore_paths = ["src", "applications", "html", "Guides"]
        ignore = lambda p: p in relative_ignore_paths
        for d in dirs:
            install_tree(d, join_path(self.projectdir, d), ignore=ignore, symlinks=True)

        etc_dir = join_path(self.projectdir, "etc")
        rewrite_environ_files(  # Adjust etc/bashrc and etc/cshrc
            edits, posix=join_path(etc_dir, "bashrc"), cshell=join_path(etc_dir, "cshrc"),
        )
        self.install_links()

    def install_links(self):
        """Add symlinks into bin/, lib/ (eg, for other applications)"""
        # Make build log visible - it contains OpenFOAM-specific information
        with working_dir(self.projectdir):
            symlink(
                join_path(os.path.relpath(self.install_log_path)),
                join_path("log." + str(self.foam_arch)),
            )

        if not self.config["link"]:
            return

        # ln -s platforms/linux64GccXXX/lib lib
        with working_dir(self.projectdir):
            if os.path.isdir(self.archlib):
                symlink(self.archlib, "lib")

        # (cd bin && ln -s ../platforms/linux64GccXXX/bin/* .)
        with working_dir(join_path(self.projectdir, "bin")):
            for f in [
                f for f in glob.glob(join_path("..", self.archbin, "*")) if os.path.isfile(f)
            ]:
                symlink(f, os.path.basename(f))


# -----------------------------------------------------------------------------


class OpenfoamOrgArch(OpenfoamArch):
    """An openfoam-org variant of OpenfoamArch"""

    def __init__(self, spec, **kwargs):
        super().__init__(spec, **kwargs)
        if "precision=lp" in spec:
            self.precision_option = "LP"
        elif "precision=sp" in spec:
            self.precision_option = "SP"
        self.update_options()

    def update_arch(self, spec):
        """Handle differences in WM_ARCH naming"""
        OpenfoamArch.update_arch(self, spec)

        # ARM64 (openfoam) -> Arm64 (openfoam-org)
        self.arch = self.arch.replace("ARM64", "Arm64")
