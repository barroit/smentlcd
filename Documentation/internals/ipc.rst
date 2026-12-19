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

The listening socket is set up via xsd_vl_server_listen_auto(), using systemd(1)
socket activation or SYSTEMD_VARLINK_LISTEN. Calling ipc_listen() without a
systemd(1) invocation context or a listening socket is fatal. Two user units
configure this:

systemd/smentlcd.socket
	Listens on %t/smentlcd.sock and activates smentlcd.service on
	connection. It sets ``FileDescriptorName = varlink`` because
	xsd_vl_server_listen_auto() matches inherited file descriptors by that
	name.

systemd/smentlcd.service
	Requires smentlcd.socket, starts ``smentlcdd start``, and restarts the
	daemon on failure after 500 ms.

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
