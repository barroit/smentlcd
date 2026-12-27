.. SPDX-License-Identifier: GPL-3.0-or-later

==================
Formatted Printing
==================

include/print.h provides formatted diagnostic output and process termination
helpers.

Message Formatting
==================

Printing macros except BUG_ON() use printf-style format strings. Lines are
formatted into a CONFIG_PR_BUF_SIZE-byte preallocated buffer (overflowing
segments are omitted rather than truncated) and use the following layout::

	[prefix ]message[; hint]

Each line ends with a newline.

pr_debug() emits output only when CONFIG_DEBUG is enabled. It prefixes each
message with the calling function name, and prepends a CLOCK_MONOTONIC
timestamp when CONFIG_PR_TIME is enabled.

Output Sink
===========

Non-fatal output passes through an output sink that defaults to synchronous
writes; pr_set_sink() overrides it. BUG() and BUG_ON() write through the
default synchronous writer without flushing and abort immediately.

API Reference
=============

.. kernel-doc:: /include/print.h
