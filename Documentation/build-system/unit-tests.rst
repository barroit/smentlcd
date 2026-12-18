.. SPDX-License-Identifier: GPL-3.0-or-later

==========
Unit Tests
==========

When CONFIG_TESTS is enabled, Makefile includes mbuild/test_unit during the
building stage. Targets matching ``build/t/unit/%`` activate that stage.
mbuild/test_unit builds standalone test plan executables under build/t/unit/,
collects test point pointers in a dedicated linker section, and orders
dependent test plan runs through .deps and .pass files.

Build and Link Rules
====================

mbuild/test_unit defines two object lists:

``obj-lib_test_unit``
	Shared test library objects built from t/unit/lib/.

``obj-test_unit``
	Test plan objects built from t/unit/.

Compilation
-----------

mbuild/test_unit appends ``-iquote t/unit/include`` to ``CFLAGS``. Unit test
objects compile through the generic ``build/%.o`` rule in mbuild/compile.
mbuild/test_unit includes the generated .d1 dependency files for both object
lists. See :doc:`incremental-build`.

When CONFIG_TESTS and CC_HAS_TOPLEVEL_REORDER are set, mbuild/flags adds
``-fno-toplevel-reorder`` to ``CFLAGS``. This prevents the compiler from
reordering top-level definitions so test point order in the section matches
source order.

Linking
-------

The ``build/t/unit/%`` rule links each test plan executable from its object
file, ``obj-lib``, and ``obj-lib_test_unit`` using ``LDFLAGS``:

.. code-block:: text

	build/t/unit/%
	├── build/t/unit/%.o
	├── $(obj-lib)
	├── $(obj-lib_test_unit)
	└── build/.flags.ld

Individual test plan targets can declare extra object files or static archives
as prerequisites. The link recipe collects all .o and .a prerequisites
automatically. A test plan target can also append target-specific linker flags
with ``private LDFLAGS``, such as ``-pthread`` or ``-Wl,--wrap=<symbol>``.

mbuild/test_unit marks ``build/t/unit/%`` and ``build/t/unit/%.o`` with
``.NOTINTERMEDIATE`` so GNU Make keeps built objects and executables after a
``.run`` target completes.

Test Point Section
==================

Each test point emits a static test_func_t pointer into a dedicated object
section:

ELF
	Section ``test``, bounded by weak linker-generated symbols
	``__start_test`` and ``__stop_test``.

Mach-O
	Section ``__DATA,__test``, bounded by ``section$start$__DATA$__test``
	and ``section$end$__DATA$__test``.

Each pointer carries :c:macro:`attr_always_used`. When CC_HAS_NO_OBJECT_ASAN is
set, it also carries :c:macro:`attr_no_asan` so AddressSanitizer doesn't emit
redzones that break the packed section layout.

Run Targets and Dependency Gating
=================================

mbuild/test_unit defines two execution targets:

``build/t/unit/run``
	Runs every ``.run`` target derived from ``obj-test_unit``.

``build/t/unit/%.run``
	Executes ``build/t/unit/%``.

When ``build/t/unit/run`` or ``build/t/unit/%.run`` appears in
``MAKECMDGOALS``, mbuild/test_unit adds ``-s`` to ``MAKEFLAGS`` to suppress
recipe echoing.

Test plan dependencies are declared as Make prerequisites between ``.run``
targets:

.. code-block:: make

	build/t/unit/foo.run: build/t/unit/bar.run

Each ``build/t/unit/%.run`` target uses two tracking files:

build/t/unit/%.pass
	Created when ``build/t/unit/%`` succeeds. Removed at the start of each
	run.

build/t/unit/%.deps
	Lists the .pass path for each ``.run`` prerequisite, one per line.
	Passed as an argument to ``build/t/unit/%``.

The recipe masks non-zero exit status from the run command so
``build/t/unit/run`` continues through the remaining test plans.
