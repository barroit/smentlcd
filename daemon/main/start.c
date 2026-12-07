// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "compiler.h"
#include "device.h"
#include "event.h"
#include "ipc.h"
#include "packet.h"
#include "playback.h"

void daemon_exec_req(struct ipc_request *req, struct ipc_response *res);

const char *help_start = "start the daemon process";

static void error_res(struct ipc_response *res, const char *str)
{
	res->type = IPC_RES_ERROR;
	res->error = str;
}

static void loop_playback(struct ipc_response *res, int fd)
{
	int err;

	playback_cleanup();

	err = playback_snapshot(fd);
	if (err) {
		error_res(res, "can't take snapshot for playback");
		return;
	}

	err = playback_sched_loop();
	if (err) {
		error_res(res, "can't schedule playback loop");
		return;
	}

	res->type = IPC_RES_SUCCESS;
}

void daemon_exec_req(struct ipc_request *req, struct ipc_response *res)
{
	if (!dev_enabled()) {
		error_res(res, "device unavailable");
		return;
	}

	switch (req->type) {
	case IPC_REQ_FRAME:
		loop_playback(res, req->fd);
		break;
	case IPC_REQ_STAT:
		res->type = IPC_RES_STAT;
		dev_stat(res->st);
	}
}

int cmd_start(int argc, const char **argv)
{
	event_init();
	ipc_init_d();
	dev_init();

	dev_setup_pollfd();
	dev_enable_hotplug();

	ipc_listen_d();
	event_start_loop();

	cc_trap();
}
