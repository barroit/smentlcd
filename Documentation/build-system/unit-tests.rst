.. SPDX-License-Identifier: GPL-3.0-or-later

==========
Unit Tests
==========

When CONFIG_TESTS is enabled, Makefile includes mbuild/test_unit during the
building stage. Targets matching build/t/unit/% activate that stage. For unit
test terminology and runtime behavior, see :doc:`../testing/unit`.

Build and Link Rules
====================

mbuild/test_unit builds shared test library objects from t/unit/lib/
(obj-lib_test_unit) and test plan objects from t/unit/ (obj-test_unit).

Compilation
-----------

mbuild/test_unit appends ``-iquote t/unit/include`` to CFLAGS and includes the
generated .d1 dependency files for both object lists. See
:doc:`incremental-build`.

When CONFIG_TESTS and CC_HAS_TOPLEVEL_REORDER are set, mbuild/flags adds
``-fno-toplevel-reorder`` to CFLAGS so test point order in the section matches
source order.

Linking
-------

Each test plan executable links with LDFLAGS:

.. code-block:: text

	build/t/unit/%
	├── build/t/unit/%.o
	├── $(obj-lib)
	├── $(obj-lib_test_unit)
	└── build/.flags.ld

Extra .o and .a prerequisites declared on a test plan target are linked
automatically. A target can also append linker flags with private LDFLAGS, such
as ``-pthread`` or ``-Wl,--wrap=<symbol>``.

mbuild/test_unit marks build/t/unit/% and build/t/unit/%.o with
.NOTINTERMEDIATE.

Test Point Section
==================

Each test point emits a static test_func_t pointer into a dedicated object
section selected by the __APPLE__ macro in t/unit/include/test.h:

Default (ELF)
	Section test, bounded by linker-generated symbols __start_test and
	__stop_test (declared weak in C).

Darwin (Mach-O)
	Section __DATA,__test, bounded by section$start$__DATA$__test and
	section$end$__DATA$__test.

Each pointer carries :c:macro:`attr_always_used`. When CC_HAS_NO_OBJECT_ASAN is
set, it also carries :c:macro:`attr_no_asan` so AddressSanitizer doesn't emit
redzones that break the packed section layout.

Run Targets and Dependency Gating
=================================

mbuild/test_unit defines two execution targets:

build/t/unit/run
	Runs every .run target derived from obj-test_unit.

build/t/unit/%.run
	Executes build/t/unit/% and pipes its output through tapview/tapview.

Test plan dependencies are declared as Make prerequisites between .run targets.
Each build/t/unit/%.run target uses two tracking files:

build/t/unit/%.pass
	Created when tapview/tapview exits zero. Removed at the start of each
	run.

build/t/unit/%.deps
	Lists the .pass path for each .run prerequisite, one per line. Passed as
	an argument to build/t/unit/%.

The recipe masks non-zero exit status from the run pipeline so
"build/t/unit/run" continues through the remaining test plans.
