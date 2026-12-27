// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include <stdio.h>
#include <stdlib.h>

#include "cli.h"
#include "libdeflate.h"

#define PADDING 10

static const char *usage[] = {
	"smentlcdctl version",
	NULL,
};

const char *help_version = "show version information";

static void show_smentlcd(void)
{
	fputs(BUILD_REPO_NAME " " BUILD_REPO_VERSION, stdout);

	printf("@%.12s", WORKTREE_HEAD);
	if (*WORKTREE_DIRTY)
		printf(" (dirty %.12s)\n", WORKTREE_DIRTY);
	else
		puts(" (clean)");
}

static void show_libdeflate(void)
{
	printf("  %-*s %s\n", PADDING, "libdeflate", LIBDEFLATE_VERSION_STRING);
}

int cmd_version(int argc, const char **argv)
{
	struct cli_entry opts[] = {
		CLI_END(),
	};

	cli_parse(argc, argv, opts, usage, CLI_NO_OPERAND);

	show_smentlcd();
	show_libdeflate();

	exit(0);
}
