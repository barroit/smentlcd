.. SPDX-License-Identifier: GPL-3.0-or-later

============
Build System
============

The build system is defined by Makefile and modular rule files under mbuild/,
and requires GNU Make 4.3 or later.

It divides builds into bootstrap, configuration, and building stages, generates
build rules and dispatch code from the command tree, links the controller and
daemon executables, tracks dependencies for incremental rebuilds, and builds and
runs unit tests.

.. toctree::
   :maxdepth: 1

   build-stages
   command-tree
   command-generation
   build-graph
   incremental-build
   unit-tests
