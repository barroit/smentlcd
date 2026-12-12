.. SPDX-License-Identifier: GPL-3.0-or-later

================
Systemd Wrappers
================

include/xsystemd.h wraps libsystemd calls whose errors aren't recoverable or
handleable in practice (verified against `systemd v259.9`_), avoiding repetitive
error checks at every call site.

Failure Handling
================

Out-of-memory failures (-ENOMEM) abort the process. Other negative errors
terminate via die_errno2(). Diagnostics include the call-site file, line number,
and function name.

API Reference
=============

.. kernel-doc:: /include/xsystemd.h

.. _systemd v259.9: https://github.com/systemd/systemd/tree/v259.9
