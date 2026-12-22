// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "cli.h"
#include "compiler.h"

static const char *usage[] = {
	"smentlcd <command> [<args>]",
	NULL,
};

int cmd_main(int argc, const char **argv)
{
	typeof(cmd_main) *cmd;
	struct cli_entry opts[] = {
		CLI_CMD_TABLE(&cmd),
		CLI_GROUP(""),
		CLI_END(),
	};

	argc = cli_parse(argc, argv, opts, usage, 0);
	cmd(argc, argv);

	cc_trap();
}
