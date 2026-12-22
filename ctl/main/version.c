// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include <stdio.h>
#include <stdlib.h>

#include "cli.h"

static const char *usage[] = {
	"smentlcdctl version",
	"smentlcdd version",
	NULL,
};

const char *help_version = "show version information";

int cmd_version(int argc, const char **argv)
{
	struct cli_entry opts[] = {
		CLI_END(),
	};

	cli_parse(argc, argv, opts, usage, CLI_NO_OPERAND);

	puts(BUILD_REPO_NAME " " BUILD_REPO_VERSION);

	printf("worktree %.12s", WORKTREE_HEAD);
	if (*WORKTREE_DIRTY)
		printf(" (%.12s)\n", WORKTREE_DIRTY);
	else
		puts(" (clean)");

	exit(0);
}
