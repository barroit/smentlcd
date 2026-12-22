// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include <stdlib.h>

#include "cli.h"
#include "ipc.h"

static const char *usage[] = {
	"smentlcdctl recover",
	NULL,
};

const char *help_recover = "re-enable a disabled device";

int cmd_recover(int argc, const char **argv)
{
	struct cli_entry opts[] = {
		CLI_END(),
	};

	struct ipc_request req = {
		.type = IPC_REQ_RECOVER,
	};

	cli_parse(argc, argv, opts, usage, CLI_NO_OPERAND);

	ipc_connect();
	ipc_call(&req, NULL);

	exit(0);
}
