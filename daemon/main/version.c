// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

#include "cli.h"
#include "libusb.h"

#define PADDING 6

static const char *usage[] = {
	"smentlcdd version",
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

static void show_libusb(void)
{
	const struct libusb_version *ver = libusb_get_version();

	printf("  %-*s %" PRIu16 ".%" PRIu16 ".%" PRIu16 ".%" PRIu16 "%s\n",
	       PADDING, "libusb", ver->major, ver->minor, ver->micro, ver->nano,
	       ver->rc);
}

int cmd_version(int argc, const char **argv)
{
	struct cli_entry opts[] = {
		CLI_END(),
	};

	cli_parse(argc, argv, opts, usage, CLI_NO_OPERAND);

	show_smentlcd();
	show_libusb();

	exit(0);
}
