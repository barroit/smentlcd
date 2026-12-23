.. SPDX-License-Identifier: GPL-3.0-or-later

=================
Memory Allocation
=================

include/xalloc.h provides memory allocation and mapping wrappers that terminate
the process on failure.

The wrappers record the source file, line number, and function name for
diagnostics.

Failure Handling
================

xcalloc() and xreallocarray() check for allocation size overflow.

When CONFIG_WARN_LARGE_ALLOC is enabled, xmalloc(), xcalloc(), xrealloc(), and
xreallocarray() report allocations greater than or equal to
CONFIG_LARGE_ALLOC_THRESHOLD.

API Reference
=============

.. kernel-doc:: /include/xalloc.h
