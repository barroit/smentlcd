.. SPDX-License-Identifier: GPL-3.0-or-later

=================
Incremental Build
=================

The build system tracks header dependencies, configuration changes, compiler
flags, and linker flags to determine which targets need to be rebuilt.

Header Dependencies
===================

Compilation passes ``-MMD -MP`` via CFLAGS to generate build/%.d. mbuild/compile
transforms build/%.d into build/%.d1 and includes the .d1 files for objects in
obj-lib, obj-lib_ctl, obj-lib_daemon, and obj-cmd. See :doc:`unit-tests` for
unit test dependencies.

Configuration Dependencies
==========================

scripts/fixconfig.sh converts CONFIG\_\* references in the source and headers
listed in build/%.d (excluding include/generated/config.h) into per-option
dependencies under include/config/. For example, CONFIG_DEBUG produces:

.. code-block:: make

	$(wildcard include/config/debug.h)

The script writes these dependencies to build/%.d1 and strips
include/generated/config.h so unrelated Kconfig changes don't rebuild every
object. See :ref:`build-system/build-stages:Configuration`.

Flag Changes
============

Three files record the compiler and linker flags:

build/.flags.cc
	Contains CFLAGS. Changes rebuild object files.

build/.flags.ld
	Contains LDFLAGS. Changes relink both executables and unit tests.

build/.flags.ld-daemon
	Contains DAEMON_LDFLAGS. Changes relink the daemon executable.

Each file depends on the .force target and uses the mv-stale-c Make macro to
update the file only when the evaluated flags change or the file is missing.
