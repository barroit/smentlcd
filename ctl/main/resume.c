// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include <stdlib.h>

#include "cli.h"
#include "ipc.h"

static const char *usage[] = {
	"smentlcdctl resume",
	NULL,
};

const char *help_resume = "resume paused playback";

int cmd_resume(int argc, const char **argv)
{
	struct cli_entry opts[] = {
		CLI_END(),
	};

	struct ipc_request req = {
		.type = IPC_REQ_RESUME,
	};

	cli_parse(argc, argv, opts, usage, CLI_NO_OPERAND);

	ipc_connect();
	ipc_call(&req, NULL);

	exit(0);
}
