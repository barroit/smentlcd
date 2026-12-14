.. SPDX-License-Identifier: GPL-3.0-or-later

==================
Formatted Printing
==================

include/print.h provides formatted diagnostic output and process termination
helpers.

Message Formatting
==================

All printing macros use printf-style format strings. Lines are formatted into a
fixed CONFIG_PR_BUF_SIZE byte buffer using the following layout::

	[prefix ]message[; hint]

``prefix`` and ``hint`` are optional. Each line ends with a newline.

pr_debug() emits output only when CONFIG_DEBUG is enabled. It prefixes each
message with the calling function name, and prepends a CLOCK_MONOTONIC
timestamp when CONFIG_PR_TIME is enabled.

pr_debug() and pr_info() write to stdout. pr_warn(), pr_err(), die(), BUG(),
and their variants write to stderr.

Output Sink
===========

Non-fatal output (pr_debug(), pr_info(), pr_warn(), pr_err(), and their
variants) passes through an output sink that defaults to synchronous writes.
pr_set_sink() installs an alternative write callback and an optional flush
callback.

Process-terminating helpers always write through the default synchronous
writer. die() and its variants call the sink's flush callback before writing and
exiting. BUG() and BUG_ON() write directly without flushing and abort
immediately.

API Reference
=============

.. kernel-doc:: /include/print.h
