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
	└── build/smentlcdctl (order-only)

For the daemon, the graph is:

.. code-block:: text

	build/daemon/main/entry
	├── build/daemon/main_entry.o
	├── $(cmd-obj-daemon_main)
	├── $(obj-lib)
	├── $(obj-lib_daemon)
	├── build/libusb.a
	└── build/smentlcdd (order-only)

The default target ``build/smentlcd`` builds the controller and daemon root
entries. 

Linking
=======

Each tree in the command tree produces an entry executable. See
:doc:`../program/command-tree`.

``mbuild/executable`` defines the link rules for both programs:

- ``build/ctl/%/entry``
- ``build/daemon/%/entry``

The rules link the object files and external static archives using the probed
compiler and linker flags. Additional prerequisites are supplied by each tree's
``.cmdnode``; see :doc:`../build-system/command-generation`.

Library object lists (``obj-lib``, ``obj-lib_ctl``, ``obj-lib_daemon``) are
defined in ``mbuild/compile``. External archives under ``build/`` are built by
``scripts/build-*.sh``.
