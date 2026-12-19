.. SPDX-License-Identifier: GPL-3.0-or-later

======================
Executable Build Graph
======================

This build system has two build graphs for executables. For the controller, the
graph is:

.. code-block:: text

	build/ctl/main/entry
	├── build/ctl/main_entry.o
	├── $(cmd-obj-ctl_main)
	├── $(obj-lib)
	├── $(obj-lib_ctl)
	├── build/libdeflate.a
	├── build/.flags.ld
	└── build/smentlcdctl (order-only)

For the daemon, the graph is:

.. code-block:: text

	build/daemon/main/entry
	├── build/daemon/main_entry.o
	├── $(cmd-obj-daemon_main)
	├── $(obj-lib)
	├── $(obj-lib_daemon)
	├── build/libusb.a
	├── build/.flags.ld
	├── build/.flags.ld-daemon
	└── build/smentlcdd (order-only)

The default target "build/smentlcd" builds the controller and daemon root
entries.

Linking
=======

Each tree in the command tree produces an entry executable. See
:doc:`command-generation`.

mbuild/executable defines the link rules for both programs:

- build/ctl/%/entry
- build/daemon/%/entry

The rules link the object files and external static archives using the linker
flags configured in mbuild/flags. Additional prerequisites are supplied by each
tree's .cmdnode. See :ref:`build-system/command-generation:Makefile Rules`.

Library object lists (obj-lib, obj-lib_ctl, obj-lib_daemon) are defined in
mbuild/compile. External static archives are built ahead of time by
scripts/build-\*.sh and hard-linked into build/ by mbuild/executable.
