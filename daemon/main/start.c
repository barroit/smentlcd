// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "compiler.h"
#include "device.h"
#include "event.h"
#include "ipc.h"
#include "playback.h"

const char *help_start = "start the daemon process";

static void ipc_cb(const struct ipc_request *req, struct ipc_response *res)
{
	if (!dev_enabled()) {
		res->type = IPC_RES_FAILURE;
		res->failure.type = IPC_FAIL_ERROR;
		res->failure.mesg = "device unavailable";
		return;
	}

	switch (req->type) {
	case IPC_REQ_PLAY:
		playback_snapshot(req->frames);
		playback_start();
		res->type = IPC_RES_SUCCESS;
		break;
	case IPC_REQ_STAT:
		res->type = IPC_RES_STAT;
		dev_stat(res->st);
	}
}

int cmd_start(int argc, const char **argv)
{
	event_init();

	dev_init();

	ipc_listen(ipc_cb);

	event_loop();

	cc_trap();
}
