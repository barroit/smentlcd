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
	int err;

	if (req->type != IPC_REQ_RECOVER && !dev_enabled()) {
		res->type = IPC_RES_FAILURE;
		res->failure.type = IPC_FAIL_ERROR;
		res->failure.mesg = "device unavailable";
		return;
	}

	res->type = IPC_RES_SUCCESS;
	switch (req->type) {
	case IPC_REQ_PLAY:
		playback_snapshot(req->frames);
		playback_start();
		break;

	case IPC_REQ_PAUSE:
		if (!playback_loaded())
			goto err_no_playback;
		if (!playback_running()) {
			res->type = IPC_RES_FAILURE;
			res->failure.type = IPC_FAIL_WARN;
			res->failure.mesg = "playback isn't running";
			break;
		}

		playback_pause();
		break;

	case IPC_REQ_RESUME:
		if (!playback_loaded())
			goto err_no_playback;
		if (playback_running()) {
			res->type = IPC_RES_FAILURE;
			res->failure.type = IPC_FAIL_WARN;
			res->failure.mesg = "playback is running";
			break;
		}

		playback_resume();
		break;

	case IPC_REQ_RESTART:
		if (!playback_loaded())
			goto err_no_playback;

		playback_start();
		break;

	case IPC_REQ_STAT:
		res->type = IPC_RES_STAT;
		dev_stat(res->st);
		break;

	case IPC_REQ_RECOVER:
		if (!dev_plugged()) {
			res->type = IPC_RES_FAILURE;
			res->failure.type = IPC_FAIL_ERROR;
			res->failure.mesg = "device isn't connected";
			break;
		}
		if (dev_enabled()) {
			res->type = IPC_RES_FAILURE;
			res->failure.type = IPC_FAIL_WARN;
			res->failure.mesg = "device is enabled";
			break;
		}

		err = dev_recover();
		if (err < 0) {
			res->type = IPC_RES_FAILURE;
			res->failure.type = IPC_FAIL_ERROR;
			res->failure.mesg = "device recovery failed, check journalctl for details";
		} else if (err) {
			res->type = IPC_RES_FAILURE;
			res->failure.type = IPC_FAIL_ERROR;
			res->failure.mesg = "transfers are still in flight";
		}
	}

	return;

err_no_playback:
	res->type = IPC_RES_FAILURE;
	res->failure.type = IPC_FAIL_ERROR;
	res->failure.mesg = "no playback loaded";
}

int cmd_start(int argc, const char **argv)
{
	event_init();

	dev_init();

	ipc_listen(ipc_cb);

	event_loop();

	cc_trap();
}
