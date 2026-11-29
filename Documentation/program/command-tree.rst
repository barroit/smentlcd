.. SPDX-License-Identifier: GPL-3.0-or-later

============
Command Tree
============

A command tree has a single root command named ``main``. Every other command has
one parent.

Command Hierarchy
=================

A parent command has one or more direct children. A leaf command has none. An
example command tree is shown below:

.. code-block:: text

	main
	├── dump
	│   └── stdin
	│       └── follow
	└── stat

In this example, ``dump`` and ``stat`` are children of ``main``. The ``dump``
branch continues through ``stdin`` to ``follow``. Both ``follow`` and ``stat`` are
leaves.

Command Entry Points
====================

Each command has a C source file at its path in the tree. For example, ``dump``
is in ``main/dump.c``. Its child ``stdin`` is in ``main/dump/stdin.c``.

The root entry point is ``cmd_main()``. Child entry points use ``cmd_`` followed
by the path below ``main``. For example:

``main.c``
	Defines ``cmd_main()``.

``main/dump.c``
	Defines ``cmd_dump()``.

``main/dump/stdin.c``
	Defines ``cmd_dump_stdin()``.

``main/dump/stdin/follow.c``
	Defines ``cmd_dump_stdin_follow()``.

See :doc:`../build-system/command-generation` for build rules.
