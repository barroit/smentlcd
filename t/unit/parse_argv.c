// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "parse_argv.h"

#include "assert.h"
#include "calc.h"
#include "test.h"

#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

static const char *usage[] = { "prog [<options>] [<args>]", NULL };
static const char *colors[] = { "auto", "always", "never", NULL };

#define expect_args(argv, opts, flags, nr)				\
do {									\
	int argc = sizeof_array(argv) - 1;				\
									\
	argc = pa_parse_args(argc, argv, opts, usage, flags);		\
	ASSERT_EQ(argc, nr);						\
	ASSERT_NULL(argv[nr]);						\
} while (0)

TEST_DEFINE_POINT(pa_empty)
{
	const char *argv[] = { "prog", NULL };
	int verbose = 1;
	struct pa_opt opts[] = {
		PA_OPT_COUNT("verbose", 'v', &verbose, "increase verbosity"),
		PA_OPT_END(),
	};

	tap->description = "pa_parse_args leaves absent options unchanged";

	expect_args(argv, opts, 0, 0);
	ASSERT_EQ(verbose, 1);
	return 0;
}

TEST_DEFINE_POINT(pa_operands)
{
	const char *argv[] = { "prog", "one", "-v", "two", "--verbose", NULL };
	int verbose = 0;
	struct pa_opt opts[] = {
		PA_OPT_COUNT("verbose", 'v', &verbose, "increase verbosity"),
		PA_OPT_END(),
	};

	tap->description = "pa_parse_args retains bare arguments in order";

	expect_args(argv, opts, 0, 2);
	ASSERT_EQ(verbose, 2);
	ASSERT_STREQ(argv[0], "one");
	ASSERT_STREQ(argv[1], "two");
	return 0;
}

TEST_DEFINE_POINT(pa_flag_cluster)
{
	const char *argv[] = { "prog", "-fvvofile", NULL };
	uint64_t flags = 2;
	int verbose = 0;
	const char *output = NULL;
	struct pa_opt opts[] = {
		PA_OPT_FLAG("force", 'f', &flags, 1, "force output"),
		PA_OPT_COUNT("verbose", 'v', &verbose, "increase verbosity"),
		PA_OPT_FILE("output", 'o', &output, "output file"),
		PA_OPT_END(),
	};

	tap->description = "a flag value consumes the rest of the cluster";

	expect_args(argv, opts, PA_NO_BARE, 0);
	ASSERT_EQ(flags, 3);
	ASSERT_EQ(verbose, 2);
	ASSERT_STREQ(output, "file");
	return 0;
}

TEST_DEFINE_POINT(pa_separate_values)
{
	const char *argv[] = {
		"prog", "-o", "-v", "--name", "--verbose", NULL,
	};
	const char *output = NULL;
	const char *name = NULL;
	int verbose = 0;
	struct pa_opt opts[] = {
		PA_OPT_FILE("output", 'o', &output, "output file"),
		PA_OPT_STRING("name", 0, &name, "name"),
		PA_OPT_COUNT("verbose", 'v', &verbose, "increase verbosity"),
		PA_OPT_END(),
	};

	tap->description = "option values can look like flags or options";

	expect_args(argv, opts, 0, 0);
	ASSERT_STREQ(output, "-v");
	ASSERT_STREQ(name, "--verbose");
	ASSERT_EQ(verbose, 0);
	return 0;
}

TEST_DEFINE_POINT(pa_abbrev)
{
	const char *argv[] = { "prog", "--col=never", NULL };
	const char *color = NULL;
	int count = 0;
	struct pa_opt opts[] = {
		PA_OPT_COUNT("count", 0, &count, "count items"),
		PA_OPT_PICK("color", 0, &color, colors, "color mode"),
		PA_OPT_END(),
	};

	tap->description = "a unique option abbreviation accepts a value";

	expect_args(argv, opts, 0, 0);
	ASSERT_STREQ(color, "never");
	ASSERT_EQ(count, 0);
	return 0;
}

TEST_DEFINE_POINT(pa_numbers)
{
	const char *argv[] = {
		"prog", "-j0x27", "--offset", "-42", "--size=4294967296",
		"-t", "-4294967297", NULL,
	};
	unsigned int jobs = 0;
	int offset = 0;
	unsigned long long size = 0;
	long long delta = 0;
	struct pa_opt opts[] = {
		PA_OPT_NUMBER("jobs", 'j', &jobs, "worker count"),
		PA_OPT_NUMBER_F("offset", 0, &offset, PA_OPT_SIGNED, "offset"),
		PA_OPT_NUMBER_F("size", 0, &size, PA_OPT_LLONG, "size"),
		PA_OPT_NUMBER_F("delta", 't', &delta,
				PA_OPT_LLONG | PA_OPT_SIGNED, "time delta"),
		PA_OPT_END(),
	};

	tap->description = "numeric options use the target width and sign";

	expect_args(argv, opts, 0, 0);
	ASSERT_EQ(jobs, 39);
	ASSERT_EQ(offset, -42);
	ASSERT_EQ(size, 4294967296ull);
	ASSERT_EQ(delta, -4294967297ll);
	return 0;
}

TEST_DEFINE_POINT(pa_unset)
{
	const char *argv[] = {
		"prog", "--no-force", "--no-verbose", "--no-jobs",
		"--no-output", "--no-color", NULL,
	};
	uint64_t flags = 3;
	int verbose = 2;
	unsigned int jobs = 4;
	const char *output = "file";
	const char *color = "always";
	struct pa_opt opts[] = {
		PA_OPT_FLAG("force", 'f', &flags, 1, "force output"),
		PA_OPT_COUNT("verbose", 'v', &verbose, "increase verbosity"),
		PA_OPT_NUMBER("jobs", 'j', &jobs, "worker count"),
		PA_OPT_FILE("output", 'o', &output, "output file"),
		PA_OPT_PICK("color", 0, &color, colors, "color mode"),
		PA_OPT_END(),
	};

	tap->description = "negated options clear their targets";

	expect_args(argv, opts, 0, 0);
	ASSERT_EQ(flags, 2);
	ASSERT_EQ(verbose, 0);
	ASSERT_EQ(jobs, 0);
	ASSERT_NULL(output);
	ASSERT_NULL(color);
	return 0;
}

TEST_DEFINE_POINT(pa_negative_name)
{
	const char *set[] = { "prog", "--no-color", NULL };
	const char *unset[] = { "prog", "--color", NULL };
	uint64_t flags = 0;
	struct pa_opt opts[] = {
		PA_OPT_FLAG("no-color", 0, &flags, 1, "disable color"),
		PA_OPT_END(),
	};

	tap->description = "option names starting with no- invert negation";

	expect_args(set, opts, 0, 0);
	ASSERT_EQ(flags, 1);
	expect_args(unset, opts, 0, 0);
	ASSERT_EQ(flags, 0);
	return 0;
}

TEST_DEFINE_POINT(pa_lax_arg)
{
	const char *number[] = { "prog", "--jobs", NULL };
	const char *string[] = { "prog", "-o", NULL };
	const char *pick[] = { "prog", "--color", NULL };
	unsigned int jobs = 1;
	const char *output = "file";
	const char *color = NULL;
	struct pa_opt opts[] = {
		PA_OPT_NUMBER_EF("jobs", 'j', &jobs, "4", PA_OPT_LAX_ARG,
				 "worker count"),
		PA_OPT_STRING_F("output", 'o', &output, PA_OPT_LAX_ARG,
				"output file"),
		PA_OPT_PICK_F("color", 0, &color, colors, PA_OPT_LAX_ARG,
			      "color mode"),
		PA_OPT_END(),
	};

	tap->description = "PA_OPT_LAX_ARG uses defaults for omitted values";

	expect_args(number, opts, 0, 0);
	ASSERT_EQ(jobs, 4);
	expect_args(string, opts, 0, 0);
	ASSERT_NULL(output);
	expect_args(pick, opts, 0, 0);
	ASSERT_STREQ(color, "auto");
	return 0;
}

TEST_DEFINE_POINT(pa_cmdmode)
{
	const char *argv[] = { "prog", "--png", "-p", NULL };
	int mode = 0;
	struct pa_opt opts[] = {
		PA_OPT_CMDMODE("png", 'p', &mode, 1, "use PNG"),
		PA_OPT_CMDMODE("gif", 'g', &mode, 2, "use GIF"),
		PA_OPT_END(),
	};

	tap->description = "the same command mode can be selected twice";

	expect_args(argv, opts, 0, 0);
	ASSERT_EQ(mode, 1);
	return 0;
}

TEST_DEFINE_POINT(pa_end_options)
{
	const char *argv[] = { "prog", "one", "-v", "--", "-v", "two", NULL };
	int verbose = 0;
	struct pa_opt opts[] = {
		PA_OPT_COUNT("verbose", 'v', &verbose, "increase verbosity"),
		PA_OPT_END(),
	};

	tap->description = "pa_parse_args returns all arguments after --";

	expect_args(argv, opts, 0, 3);
	ASSERT_EQ(verbose, 1);
	ASSERT_STREQ(argv[0], "one");
	ASSERT_STREQ(argv[1], "-v");
	ASSERT_STREQ(argv[2], "two");
	return 0;
}

TEST_DEFINE_POINT(pa_stop_bare)
{
	const char *argv[] = { "prog", "-v", "file", "-v", NULL };
	int verbose = 0;
	struct pa_opt opts[] = {
		PA_OPT_COUNT("verbose", 'v', &verbose, "increase verbosity"),
		PA_OPT_END(),
	};

	tap->description = "PA_STOP_BARE stops at the first bare argument";

	expect_args(argv, opts, PA_STOP_BARE, 2);
	ASSERT_EQ(verbose, 1);
	ASSERT_STREQ(argv[0], "file");
	ASSERT_STREQ(argv[1], "-v");
	return 0;
}

TEST_DEFINE_POINT(pa_stop_unknown_flag)
{
	const char *argv[] = { "prog", "-vxv", "-v", NULL };
	int verbose = 0;
	struct pa_opt opts[] = {
		PA_OPT_COUNT("verbose", 'v', &verbose, "increase verbosity"),
		PA_OPT_END(),
	};

	tap->description = "PA_STOP_UNKNOWN returns the unparsed flags";

	expect_args(argv, opts, PA_STOP_UNKNOWN, 2);
	ASSERT_EQ(verbose, 1);
	ASSERT_STREQ(argv[0], "-xv");
	ASSERT_STREQ(argv[1], "-v");
	return 0;
}

TEST_DEFINE_POINT(pa_no_neg)
{
	const char *argv[] = { "prog", "--no-verbose", "-v", NULL };
	int verbose = 2;
	struct pa_opt opts[] = {
		PA_OPT_COUNT_F("verbose", 'v', &verbose, PA_OPT_NO_NEG,
			       "increase verbosity"),
		PA_OPT_END(),
	};

	tap->description = "PA_OPT_NO_NEG makes the negated option unknown";

	expect_args(argv, opts, PA_STOP_UNKNOWN, 2);
	ASSERT_EQ(verbose, 2);
	ASSERT_STREQ(argv[0], "--no-verbose");
	ASSERT_STREQ(argv[1], "-v");
	return 0;
}

static int cmd_play(int argc, const char **argv)
{
	return 0;
}

static int cmd_stat(int argc, const char **argv)
{
	return 1;
}

TEST_DEFINE_POINT(pa_command)
{
	const char *argv[] = { "prog", "-v", "play", "-v", "file", NULL };
	pa_command_fn cmd = NULL;
	int verbose = 0;
	struct pa_opt opts[] = {
		PA_OPT_COUNT("verbose", 'v', &verbose, "increase verbosity"),
		PA_OPT_CMD("stat", &cmd, cmd_stat, "show status"),
		PA_OPT_CMD("play", &cmd, cmd_play, "play image"),
		PA_OPT_END(),
	};

	tap->description = "pa_parse_args keeps the command and its arguments";

	expect_args(argv, opts, 0, 3);
	ASSERT_TRUE(cmd == cmd_play);
	ASSERT_EQ(verbose, 1);
	ASSERT_STREQ(argv[0], "play");
	ASSERT_STREQ(argv[1], "-v");
	ASSERT_STREQ(argv[2], "file");
	return 0;
}

TEST_DEFINE_POINT(pa_lax_cmd)
{
	const char *argv[] = { "prog", "--png", "file", NULL };
	pa_command_fn cmd = cmd_play;
	struct pa_opt opts[] = {
		PA_OPT_CMD("stat", &cmd, cmd_stat, "show status"),
		PA_OPT_CMD("play", &cmd, cmd_play, "play image"),
		PA_OPT_END(),
	};

	tap->description = "PA_LAX_CMD inserts the default command";

	expect_args(argv, opts, PA_LAX_CMD, 3);
	ASSERT_TRUE(cmd == cmd_play);
	ASSERT_STREQ(argv[0], "play");
	ASSERT_STREQ(argv[1], "--png");
	ASSERT_STREQ(argv[2], "file");
	return 0;
}

TEST_DEFINE_POINT(pa_lax_cmd_bare)
{
	const char *argv[] = { "prog", "file", "-v", "stat", NULL };
	pa_command_fn cmd = cmd_play;
	int verbose = 0;
	struct pa_opt opts[] = {
		PA_OPT_COUNT("verbose", 'v', &verbose, "increase verbosity"),
		PA_OPT_CMD("stat", &cmd, cmd_stat, "show status"),
		PA_OPT_CMD("play", &cmd, cmd_play, "play image"),
		PA_OPT_END(),
	};

	tap->description = "PA_LAX_CMD ends command lookup at an operand";

	expect_args(argv, opts, PA_LAX_CMD, 3);
	ASSERT_TRUE(cmd == cmd_play);
	ASSERT_EQ(verbose, 1);
	ASSERT_STREQ(argv[0], "play");
	ASSERT_STREQ(argv[1], "file");
	ASSERT_STREQ(argv[2], "stat");
	return 0;
}

static int parse_status(int argc, const char **argv, struct pa_opt *opts,
			uint64_t flags)
{
	pid_t pid = fork();
	pid_t waited;
	int status;
	int exited;

	ASSERT_GE(pid, 0);
	if (!pid) {
		if (!freopen("/dev/null", "w", stdout) ||
		    !freopen("/dev/null", "w", stderr))
			_exit(127);

		pa_parse_args(argc, argv, opts, usage, flags);
		_exit(127);
	}

	waited = waitpid(pid, &status, 0);
	ASSERT_EQ(waited, pid);

	exited = WIFEXITED(status);
	ASSERT_TRUE(exited);
	return WEXITSTATUS(status);
}

TEST_DEFINE_POINT(pa_help)
{
	const char *flag[] = { "prog", "-h", NULL };
	const char *option[] = { "prog", "--help", NULL };
	int verbose = 0;
	struct pa_opt opts[] = {
		PA_OPT_GROUP("Options"),
		PA_OPT_COUNT("verbose", 'v', &verbose, "increase verbosity"),
		PA_OPT_END(),
	};
	int status;

	tap->description = "pa_parse_args exits with zero for help";

	status = parse_status(2, flag, opts, 0);
	ASSERT_EQ(status, 0);

	status = parse_status(2, option, opts, 0);
	ASSERT_EQ(status, 0);
	return 0;
}

TEST_DEFINE_POINT(pa_no_bare)
{
	const char *argv[] = { "prog", "file", NULL };
	struct pa_opt opts[] = { PA_OPT_END() };
	int status;

	tap->description = "PA_NO_BARE rejects bare arguments";

	status = parse_status(2, argv, opts, PA_NO_BARE);
	ASSERT_EQ(status, 128);
	return 0;
}

TEST_DEFINE_POINT(pa_unknown_command)
{
	const char *argv[] = { "prog", "stop", NULL };
	pa_command_fn cmd = NULL;
	struct pa_opt opts[] = {
		PA_OPT_CMD("play", &cmd, cmd_play, "play image"),
		PA_OPT_END(),
	};
	int status;

	tap->description = "pa_parse_args rejects an unknown command";

	status = parse_status(2, argv, opts, 0);
	ASSERT_EQ(status, 128);
	return 0;
}

TEST_DEFINE_POINT(pa_ambiguous)
{
	const char *argv[] = { "prog", "--ver", NULL };
	int verbose = 0;
	int version = 0;
	struct pa_opt opts[] = {
		PA_OPT_COUNT("verbose", 'v', &verbose, "increase verbosity"),
		PA_OPT_COUNT("version", 0, &version, "show version"),
		PA_OPT_END(),
	};
	int status;

	tap->description = "pa_parse_args rejects ambiguous abbreviations";

	status = parse_status(2, argv, opts, 0);
	ASSERT_EQ(status, 128);
	return 0;
}

TEST_DEFINE_POINT(pa_missing_value)
{
	const char *flag[] = { "prog", "-o", NULL };
	const char *option[] = { "prog", "--output", NULL };
	const char *output = NULL;
	struct pa_opt opts[] = {
		PA_OPT_FILE("output", 'o', &output, "output file"),
		PA_OPT_END(),
	};
	int status;

	tap->description = "pa_parse_args rejects missing required values";

	status = parse_status(2, flag, opts, 0);
	ASSERT_EQ(status, 128);

	status = parse_status(2, option, opts, 0);
	ASSERT_EQ(status, 128);
	return 0;
}

TEST_DEFINE_POINT(pa_invalid_pick)
{
	const char *argv[] = { "prog", "--color=blue", NULL };
	const char *color = NULL;
	struct pa_opt opts[] = {
		PA_OPT_PICK("color", 0, &color, colors, "color mode"),
		PA_OPT_END(),
	};
	int status;

	tap->description = "PA_OPT_PICK rejects values outside the choices";

	status = parse_status(2, argv, opts, 0);
	ASSERT_EQ(status, 128);
	return 0;
}

TEST_DEFINE_POINT(pa_conflicting_modes)
{
	const char *argv[] = { "prog", "--png", "--gif", NULL };
	int mode = 0;
	struct pa_opt opts[] = {
		PA_OPT_CMDMODE("png", 'p', &mode, 1, "use PNG"),
		PA_OPT_CMDMODE("gif", 'g', &mode, 2, "use GIF"),
		PA_OPT_END(),
	};
	int status;

	tap->description = "command modes sharing a target are exclusive";

	status = parse_status(3, argv, opts, 0);
	ASSERT_EQ(status, 128);
	return 0;
}
