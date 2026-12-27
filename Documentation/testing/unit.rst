.. SPDX-License-Identifier: GPL-3.0-or-later

============
Unit Testing
============

Unit tests live under t/unit/ and run as standalone TAP 14 executables. This
documentation uses the following terms:

test plan
	A source file under t/unit/ built into a single executable under
	build/t/unit/.

test point
	A single test function registered inside a test plan.

For build, link, and section mechanics, see :doc:`../build-system/unit-tests`.

Running Tests
=============

Running unit tests requires CONFIG_TESTS. Two targets run test plans and pipe
their output through tapview/tapview:

make build/t/unit/run
	Builds and runs all test plans.

make build/t/unit/<name>.run
	Builds and runs one test plan and its prerequisite plans.

A test plan executable can also run directly to emit raw TAP 14 output:

.. code-block:: sh

	build/t/unit/<name> [build/t/unit/<name>.deps]

Without the .deps argument, prerequisite verification is skipped.

Defining Test Points
====================

A test plan includes assert.h and test.h and registers test points with
TEST_DEFINE_POINT():

.. code-block:: c

	#include "foo.h"

	#include "assert.h"
	#include "test.h"

	TEST_DEFINE_POINT(foo_bar)
	{
		int ret;

		tap->description = "foo returns zero on valid input";

		ret = foo();
		ASSERT_EQ(ret, 0);
		return 0;
	}

The __test\_ prefix added by TEST_DEFINE_POINT() prevents symbol collisions
with tested library functions of the same name.

Execution Flow
==============

t/unit/lib/main.c provides main() for every test plan.

At startup, main() line-buffers stdout and stderr with setvbuf(). This keeps
stdout and stderr ordered, preserves earlier output on crashes or bailouts, and
avoids duplicating buffered TAP lines across fork() calls.

main() prints "TAP version 14" and then verifies prerequisites if argv[1] is
present. It checks each .pass path listed in the .deps file with stat(). If any
file is missing, it prints "Bail out!" with the missing paths and exits with
status 1.

If the test point section is empty, main() prints "1..0 # skip" and exits with
status 0.

Otherwise, main() calls test_init() with a zeroed struct tap and registers
test_exit() with atexit(). Comments from test_init() print first. A bailout
exits with status 1, and a non-zero directive skips the plan with "1..0 # skip"
and exits with status 0.

main() then prints ``1..N # <program>`` and invokes each test point in section
order with a fresh zeroed struct tap. A zero return emits ``ok <n>`` and a
non-zero return emits ``not ok <n>``, with any description and directive
(TAP_TODO or TAP_SKIP) on the same line, followed by any comments and bailout on
separate lines.

Because assertions return immediately on failure, description is assigned before
the first assertion.

Setup and Cleanup
=================

test_exit() runs even if test_init() skips or bails out.

For per-point heap allocations, test_free() pairs with attr_cleanup() so memory
is released on early assertion returns.

Assertions
==========

t/unit/include/assert.h provides assertion macros for boolean, integer, pointer,
NULL, string, and memory checks. Each macro evaluates its operands once. On
failure, it prints a ``file:line:func(): ...`` diagnostic to stderr and returns
-1 from the enclosing function.

API Reference
=============

.. kernel-doc:: /t/unit/include/test.h

.. kernel-doc:: /t/unit/include/assert.h
