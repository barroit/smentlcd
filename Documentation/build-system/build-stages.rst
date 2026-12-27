.. SPDX-License-Identifier: GPL-3.0-or-later

============
Build Stages
============

Bootstrap creates build/.bootstrap, and configuration creates build/.configure.
These stamp files mark stage completion and gate later stages.

Bootstrap
=========

``make bootstrap`` (defined in mbuild/bootstrap) records compiler and linker
metadata, repository constants, host information, and the current UTF-8 locale,
if any, under build/probe/.

Toolchain Selection
-------------------

scripts/probe-tools.sh tries CC and LD first if both are set. On Darwin it next
tries clang with ld64.lld. On all hosts it then tries gcc with ld.bfd, followed
by clang with ld.lld. It selects the first pair that meets both requirements:

- The compiler is GCC 12 or later, or Clang 18 or later.
- The linker is BFD or LLD and can successfully link a test program using the
  selected compiler.

Compiler / Linker Metadata
--------------------------

build/probe/{cc,ld}/program
	The program path found by the probe.

build/probe/{cc,ld}/id
	The compiler ID (gcc or clang) or linker ID (bfd or lld).

build/probe/{cc,ld}/version
	The version encoded as ``major * 1000 + minor``.

build/probe/{cc,ld}/name
	The program's human-readable name.

build/probe/{cc,ld}/features
	One ``NAME=y`` assignment per successful feature probe, readable by
	gmake(1).

scripts/probe-tools.sh runs scripts/probe-cc.sh and scripts/probe-ld.sh for
metadata; mbuild/bootstrap runs scripts/probe-cc-features.sh and
scripts/probe-ld-features.sh for features.

Compiler Feature Detection
~~~~~~~~~~~~~~~~~~~~~~~~~~

scripts/probe-cc-features.sh runs flag tests (compile and assemble an empty
file, ``-c``) and program tests (compile supplied C source to assembly, ``-S``).
Both pass ``-Werror``.

Linker Feature Detection
~~~~~~~~~~~~~~~~~~~~~~~~

scripts/probe-ld-features.sh links a test object with the selected compiler and
linker using each test's ``-Wl,<flag>`` flags.

Repository-Specific Constants
-----------------------------

build/probe/repo/name
	The project's name.

build/probe/repo/version
	The project's version.

Host Information
----------------

build/probe/host/id
	The host's platform ID, such as linux or darwin.

build/probe/host/arch
	The host's architecture.

build/probe/host/name
	The distribution's PRETTY_NAME on Linux, macOS <version> on Darwin, or
	FreeBSD <version> on FreeBSD.

UTF-8 Locale
------------

build/probe/utf8/locale
	The current LC_CTYPE value if it uses UTF-8, or an empty file otherwise.

This value supplies the Kconfig default for CONFIG_UTF8_LOCALE. See
:ref:`core-api/unicode:Locale Initialization`.

Configuration
=============

Kconfig reads the bootstrap results to populate the menu title, set defaults,
and gate toolchain-dependent options.

Configuration Targets
---------------------

alldefconfig
	Writes each Kconfig symbol's default value to build/.config and produces
	the generated configuration artifacts.

menuconfig
	Opens the configuration menu. On exit, writes the generated
	configuration artifacts and touches build/.configure if build/.config
	exists.

Configuration Files
-------------------

Kconfig produces the following configuration and dependency files:

build/.config
	The Kconfig state file.

include/config/auto.conf
	The config file in a format readable by gmake(1).

include/config/<option>.h
	Per-option dependency headers for incremental builds. See
	:ref:`build-system/incremental-build:Configuration Dependencies`.

include/generated/config.h
	The header file containing the generated CONFIG\_\* macros. mbuild/flags
	injects it via ``-include include/generated/config.h``.

Building
========

Compilation, linking, flag generation, symlink, test, and program installation
targets activate this stage.

Host ID and compiler features determine library object selection in
mbuild/compile. Together with toolchain metadata and include/config/auto.conf,
they also determine the flags set by mbuild/flags. See :doc:`command-generation`
and :doc:`build-graph`.

If CONFIG_EMBED_CONFIG is enabled and CC_EMITS_ELF or CC_EMITS_MACH is set,
mbuild/flags appends linker flags to embed build/.config in linked executables.
With CONFIG_TESTS enabled, Makefile includes mbuild/test_unit. See
:doc:`unit-tests`.

Generated Headers
-----------------

mbuild/compile defines the object compilation rules and injects every
include/generated/% prerequisite via ``-include``. All compiled objects include
build.h and features.h:

include/generated/build.h
	Compiler and linker IDs and versions, repository constants, and host
	information.

include/generated/features.h
	Macros for the detected compiler and linker features.

include/generated/worktree.h
	Git commit ID (WORKTREE_HEAD) and dirty diff hash (WORKTREE_DIRTY),
	included only by the controller and daemon version objects.

Executable Targets
------------------

mbuild/executable defines the root entry executables, symlinks, and default
target. See :doc:`build-graph`.

Installation Targets
--------------------

mbuild/install provides install and uninstall targets for the executables and
systemd(1) user units (install, uninstall, and their -program and -systemd
variants), plus separate install-udev and uninstall-udev targets for the
system-wide udev rule. See :doc:`../user-guide/installation`.

Clean Targets
-------------

clean
	Removes build outputs, command headers under
	include/generated/{ctl,daemon}, and generated \*_entry.c sources while
	preserving bootstrap results and configuration.

distclean
	Removes build/, include/config/, and include/generated/.
