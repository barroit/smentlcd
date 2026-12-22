// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "atexit.h"
#include "cli.h"
#include "compiler.h"
#include "unicode.h"

static const char *usage[] = {
	"smentlcdctl <command> [<args>]",
	NULL,
};

int cmd_main(int argc, const char **argv)
{
	int (*cmd)(int argc, const char **argv);
	struct cli_entry opts[] = {
		CLI_CMD_TABLE(&cmd),
		CLI_END(),
	};

	atexit_setup();
	uc_force_utf8_ctype();

	argc = cli_parse(argc, argv, opts, usage, 0);
	cmd(argc, argv);

	cc_trap();
}
