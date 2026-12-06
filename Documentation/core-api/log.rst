.. SPDX-License-Identifier: GPL-3.0-or-later

=======
Logging
=======

include/log.h provides formatted logging, diagnostics, and error reporting.

Message Formatting
==================

All logging functions and macros use printf-style format strings.

Messages have the following format::

	[prefix ]message[; hint]

``prefix`` and ``hint`` are optional. Each message ends with a newline.

Output Backend
==============

.. c:var:: log_vwritef_fn log_vwritef

   Output handler for log_writef() and logging macros.

   Defaults to __log_vwritef(). Assigning another handler customizes output.

API Reference
=============

.. kernel-doc:: /include/log.h
