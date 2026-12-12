// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include <stdlib.h>

#include "ipc.h"

const char *help_resume = "resume paused playback";

int cmd_resume(int argc, const char **argv)
{
	struct ipc_request req = {
		.type = IPC_REQ_RESUME,
	};

	ipc_connect();
	ipc_call(&req, NULL);

	exit(0);
}
