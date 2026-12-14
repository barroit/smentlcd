// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include <stdlib.h>

#include "ipc.h"
#include "parse_argv.h"
#include "print.h"

static const char *usage[] = {
	"smentlcdctl restart",
	NULL,
};

const char *help_restart = "restart playback from the first frame";

int cmd_restart(int argc, const char **argv)
{
	struct pa_opt opts[] = {
		PA_OPT_END(),
	};

	struct ipc_request req = {
		.type = IPC_REQ_RESTART,
	};

	argc = pa_parse_args(argc, argv, opts, usage, PA_NO_BARE);
	if (argc)
		die("unexpected argument '%s'", argv[0]);

	ipc_connect();
	ipc_call(&req, NULL);

	exit(0);
}
