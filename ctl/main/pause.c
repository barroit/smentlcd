// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include <stdlib.h>

#include "ipc.h"

const char *help_pause = "pause playback";

int cmd_pause(int argc, const char **argv)
{
	struct ipc_request req = {
		.type = IPC_REQ_PAUSE,
	};

	ipc_connect();
	ipc_call(&req, NULL);

	exit(0);
}
