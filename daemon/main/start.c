// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include <stdlib.h>

#include "cli.h"
#include "device.h"
#include "event.h"
#include "ipc.h"
#include "playback.h"
#include "print.h"
#include "wqueue.h"

static const char *usage[] = {
	"smentlcdd start",
	NULL,
};

const char *help_start = "start the daemon process";

static void ipc_cb(const struct ipc_request *req, struct ipc_response *res)
{
	int err;

	if (!dev_plugged) {
		res->type = IPC_RES_FAILURE;
		res->failure.type = IPC_FAIL_ERROR;
		res->failure.msg = "device is not connected";
		return;
	}

	if (req->type != IPC_REQ_RECOVER && !dev_enabled) {
		res->type = IPC_RES_FAILURE;
		res->failure.type = IPC_FAIL_ERROR;
		res->failure.msg = "device is disabled; run 'smentlcdctl recover'";
		return;
	}

	res->type = IPC_RES_SUCCESS;
	switch (req->type) {
	case IPC_REQ_PLAY:
		playback_snapshot(req->frames);
		playback_start();
		break;

	case IPC_REQ_PAUSE:
		if (!playback_loaded)
			goto err_no_playback;
		if (!playback_running) {
			res->type = IPC_RES_FAILURE;
			res->failure.type = IPC_FAIL_WARN;
			res->failure.msg = "playback is not running";
			break;
		}

		playback_pause();
		break;

	case IPC_REQ_RESUME:
		if (!playback_loaded)
			goto err_no_playback;
		if (playback_running) {
			res->type = IPC_RES_FAILURE;
			res->failure.type = IPC_FAIL_WARN;
			res->failure.msg = "playback is already running";
			break;
		}

		playback_resume();
		break;

	case IPC_REQ_RESTART:
		if (!playback_loaded)
			goto err_no_playback;

		playback_start();
		break;

	case IPC_REQ_STAT:
		res->type = IPC_RES_STAT;
		dev_stat(res->st);
		break;

	case IPC_REQ_RECOVER:
		if (dev_enabled) {
			res->type = IPC_RES_FAILURE;
			res->failure.type = IPC_FAIL_WARN;
			res->failure.msg = "device is already enabled";
			break;
		}

		err = dev_recover();
		if (err) {
			res->type = IPC_RES_FAILURE;
			res->failure.type = IPC_FAIL_ERROR;
			res->failure.msg = "device recovery failed; check journalctl for details";
		}
	}

	return;

err_no_playback:
	res->type = IPC_RES_FAILURE;
	res->failure.type = IPC_FAIL_ERROR;
	res->failure.msg = "no playback loaded";
}

int cmd_start(int argc, const char **argv)
{
	int err;
	struct cli_entry opts[] = {
		CLI_END(),
	};

	cli_parse(argc, argv, opts, usage, CLI_NO_OPERAND);

	event_init();

	err = wq_init();
	if (!err)
		pr_set_sink(wq_write, wq_exit);

	dev_init();

	ipc_listen(ipc_cb);

	event_loop();

	if (!err)
		wq_exit();

	exit(0);
}
