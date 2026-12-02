.. SPDX-License-Identifier: GPL-3.0-or-later

============
Command Tree
============

The command system is structured as a tree. This documentation uses the
following terms:

``command tree``
	The entire command hierarchy.

``node``
	A command represented by a source file.

``tree``
	A hierarchy of a source file and a directory sharing the same file stem.

``root tree``
	The topmost tree in the hierarchy with no parent command.

``subtree``
	A tree contained within another tree.

``parent command``
	The top-level node of a tree.

``child command``
	A node directly under the parent command in a tree that can be a leaf
	command or a subtree.

``leaf command``
	A node with no child commands.

Command Source Hierarchy
========================

A command tree looks like this:

.. code-block:: text

	$ tree command
	command
	├── main
	│   ├── network
	│   │   ├── disable.c
	│   │   ├── enable.c
	│   │   ├── proxy
	│   │   │   ├── disable.c
	│   │   │   └── enable.c
	│   │   └── proxy.c
	│   ├── network.c
	│   ├── play.c
	│   ├── read
	│   │   ├── file.c
	│   │   ├── pipe.c
	│   │   └── stdin.c
	│   ├── read.c
	│   ├── stat.c
	│   └── version.c
	└── main.c

Here, ``command/`` is a container and not part of the command tree. ``main`` is
the root tree containing subtrees:

- ``network``
- ``read``

Within the ``network`` subtree:

- ``network`` is the parent command
- ``enable``, ``disable``, and ``proxy`` are child commands
- ``enable`` and ``disable`` are also leaf commands
- ``proxy`` is also a subtree

Command Node
============

Each node defines a command entry point and help message:

.. code-block:: c

	const char *help_<node_path> = "a brief usage description"

	int cmd_<node_path>(int argc, const char **argv)
	{
		// ...
	}

The symbol pattern is ``cmd_<node_name>``, where ``node_name`` is the command
file system path excluding the ``main`` component. For example:

============================ ================== ===================
File System Path             Entry Point Symbol Help Message Symbol
============================ ================== ===================
command/main/play.c          cmd_play           help_play
command/main/network.c       cmd_network        help_network
command/main/network/proxy.c cmd_network_proxy  help_network_proxy
============================ ================== ===================

The root tree's entry point is an exception: its entry point symbol is
``cmd_main()``, and it doesn't require a help message symbol. It's also the
program's entry point.

The root tree's entry point is an exception: its symbol is ``cmd_main()``, and
it doesn't require a help message symbol. It's also the program's entry point.
