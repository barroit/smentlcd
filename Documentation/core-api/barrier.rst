.. SPDX-License-Identifier: GPL-3.0-or-later

===============
Memory Barriers
===============

include/barrier.h provides atomic memory access and synchronization primitives
using the compiler's __atomic builtins.

Memory Ordering
===============

For ordering semantics, see the Linux kernel's
Documentation/memory-barriers.txt.

API Reference
=============

.. kernel-doc:: /include/barrier.h
