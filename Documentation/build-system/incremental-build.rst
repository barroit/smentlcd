.. SPDX-License-Identifier: GPL-3.0-or-later

=================
Incremental Build
=================

Header Dependencies
===================

Compilation passes ``-MMD -MP`` via CFLAGS to generate build/%.d. mbuild/compile
transforms build/%.d into build/%.d1 and includes the .d1 files for objects in
obj-lib, obj-lib_ctl, obj-lib_daemon, and obj-cmd. See :doc:`unit-tests` for
unit test dependencies.

Configuration Dependencies
==========================

mbuild/compile passes the source and headers from build/%.d (excluding
include/generated/config.h) to scripts/fixconfig.sh, which converts CONFIG\_\*
references into per-option dependencies under include/config/ by lowercasing
each name and replacing "_" with "/". For example, CONFIG_UTF8_LOCALE produces:

.. code-block:: make

	$(wildcard include/config/utf8/locale.h)

scripts/fixconfig.sh also strips include/generated/config.h from build/%.d1 so
unrelated Kconfig changes don't rebuild every object. See
:ref:`build-system/build-stages:Configuration`.

Flag Changes
============

Three files record the compiler and linker flags:

build/.flags.cc
	Contains CFLAGS. Changes rebuild object files.

build/.flags.ld
	Contains LDFLAGS. Changes relink command-tree entry executables and unit
	tests.

build/.flags.ld-daemon
	Contains DAEMON_LDFLAGS. Changes relink daemon entry executables.

Each file depends on .force and uses mv-stale-c to update only when the
evaluated flags change.
