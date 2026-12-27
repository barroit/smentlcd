.. SPDX-License-Identifier: GPL-3.0-or-later

======================
Executable Build Graph
======================

For the controller root executable, the build graph is:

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

Each tree in the command tree has a link rule under build/{ctl,daemon}/%/entry
in mbuild/executable that can produce an entry executable when requested. See
:ref:`build-system/command-generation:Makefile Rules`.

External static archives are built ahead of time by scripts/build-\*.sh and
hard-linked into build/ by mbuild/executable.
