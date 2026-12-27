.. SPDX-License-Identifier: GPL-3.0-or-later

===========================
Inter-Process Communication
===========================

include/ipc.h provides the client and daemon IPC layer over Varlink (see
:doc:`../protocol/ipc`).

Setup and transport failures are fatal.

Daemon Server
=============

ipc_listen() attaches the Varlink server to the daemon event loop, so it must be
called after event_init().

ipc_listen() verifies a systemd(1) invocation context via
sd_id128_get_invocation(), then acquires the listening socket through
xsd_vl_server_listen_auto() (using socket activation or SYSTEMD_VARLINK_LISTEN).
Missing either is fatal. Two user units configure this:

systemd/smentlcd.socket
	Listens on %t/smentlcd.sock and activates smentlcd.service on
	connection. It sets ``FileDescriptorName = varlink`` because
	xsd_vl_server_listen_auto() matches inherited file descriptors by that
	name.

systemd/smentlcd.service
	Starts ``smentlcdd start`` via smentlcd.socket and restarts on failure.

For IPC_REQ_PLAY, the IPC layer owns the passed file descriptor and mapping
lifecycle. Frame and delay buffers are released once the handler returns, so
handlers must copy any data they retain.

Controller Client
=================

Calls are synchronous and time out after CONFIG_IPC_REQ_TIMEOUT microseconds.

When the daemon returns a failure, ipc_call() terminates the controller based on
severity:

IPC_FAIL_WARN
	Logs a warning and exits with EXIT_SUCCESS.

IPC_FAIL_ERROR
	Logs an error and exits with EXIT_FAILURE.

IPC_FAIL_FATAL
	Terminates via die().

API Reference
=============

.. kernel-doc:: /include/ipc.h
