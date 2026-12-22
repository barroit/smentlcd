// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "cli.h"

#include "assert.h"
#include "calc.h"
#include "test.h"

#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

static const char *usage[] = { "prog [<options>] [<args>]", NULL };
static const char *colors[] = { "auto", "always", "never", NULL };

#define expect_args(argv, ents, flags, nr)				\
do {									\
	int argc = sizeof_array(argv) - 1;				\
									\
	argc = cli_parse(argc, argv, ents, usage, flags);		\
	ASSERT_EQ(argc, nr);						\
	ASSERT_NULL(argv[nr]);						\
} while (0)

TEST_DEFINE_POINT(cli_empty)
{
	const char *argv[] = { "prog", NULL };
	int verbose = 1;
	struct cli_entry ents[] = {
		CLI_COUNT("verbose", 'v', "increase verbosity", &verbose),
		CLI_END(),
	};

	tap->description = "cli_parse leaves absent options unchanged";

	expect_args(argv, ents, 0, 0);
	ASSERT_EQ(verbose, 1);
	return 0;
}

TEST_DEFINE_POINT(cli_operands)
{
	const char *argv[] = {
		"prog", "one", "-v", "-", "two", "--verbose", NULL,
	};
	int verbose = 0;
	struct cli_entry ents[] = {
		CLI_COUNT("verbose", 'v', "increase verbosity", &verbose),
		CLI_END(),
	};

	tap->description = "cli_parse retains operands and dash in order";

	expect_args(argv, ents, 0, 3);
	ASSERT_EQ(verbose, 2);
	ASSERT_STREQ(argv[0], "one");
	ASSERT_STREQ(argv[1], "-");
	ASSERT_STREQ(argv[2], "two");
	return 0;
}

TEST_DEFINE_POINT(cli_flag_cluster)
{
	const char *argv[] = { "prog", "-fvvofile", NULL };
	uint64_t flags = 2;
	int verbose = 0;
	const char *output = NULL;
	struct cli_entry ents[] = {
		CLI_FLAG("force", 'f', "force output", &flags, 1),
		CLI_COUNT("verbose", 'v', "increase verbosity", &verbose),
		CLI_PATH("output", 'o', "output file", &output),
		CLI_END(),
	};

	tap->description = "a flag value consumes the rest of the cluster";

	expect_args(argv, ents, CLI_NO_OPERAND, 0);
	ASSERT_EQ(flags, 3);
	ASSERT_EQ(verbose, 2);
	ASSERT_STREQ(output, "file");
	return 0;
}

TEST_DEFINE_POINT(cli_separate_values)
{
	const char *argv[] = {
		"prog", "-o", "-v", "--name", "--verbose", NULL,
	};
	const char *output = NULL;
	const char *name = NULL;
	int verbose = 0;
	struct cli_entry ents[] = {
		CLI_PATH("output", 'o', "output file", &output),
		CLI_STRING("name", 0, "name", &name),
		CLI_COUNT("verbose", 'v', "increase verbosity", &verbose),
		CLI_END(),
	};

	tap->description = "option values can look like flags or options";

	expect_args(argv, ents, 0, 0);
	ASSERT_STREQ(output, "-v");
	ASSERT_STREQ(name, "--verbose");
	ASSERT_EQ(verbose, 0);
	return 0;
}

TEST_DEFINE_POINT(cli_abbrev)
{
	const char *argv[] = { "prog", "--col=never", NULL };
	const char *color = NULL;
	int count = 0;
	struct cli_entry ents[] = {
		CLI_COUNT("count", 0, "count items", &count),
		CLI_CHOICE("color", 0, "color mode", &color, colors),
		CLI_END(),
	};

	tap->description = "a unique option abbreviation accepts a value";

	expect_args(argv, ents, 0, 0);
	ASSERT_STREQ(color, "never");
	ASSERT_EQ(count, 0);
	return 0;
}

TEST_DEFINE_POINT(cli_numbers)
{
	const char *argv[] = {
		"prog", "-j0x27", "--offset", "-42", "--size=4294967296",
		"-t", "-4294967297", NULL,
	};
	uint64_t jobs = 0;
	int64_t offset = 0;
	uint64_t size = 0;
	int64_t delta = 0;
	struct cli_entry ents[] = {
		CLI_NUMBER("jobs", 'j', "worker count", &jobs),
		CLI_NUMBER("offset", 0, "offset", &offset, NULL,
			   CLI_OPT_SIGNED),
		CLI_NUMBER("size", 0, "size", &size),
		CLI_NUMBER("delta", 't', "time delta", &delta, NULL,
			   CLI_OPT_SIGNED),
		CLI_END(),
	};

	tap->description = "numeric options parse 64-bit values and sign";

	expect_args(argv, ents, 0, 0);
	ASSERT_EQ(jobs, 39);
	ASSERT_EQ(offset, -42);
	ASSERT_EQ(size, 4294967296ull);
	ASSERT_EQ(delta, -4294967297ll);
	return 0;
}

TEST_DEFINE_POINT(cli_negate)
{
	const char *argv[] = {
		"prog", "--no-force", "--no-verbose", "--no-jobs",
		"--no-output", "--no-color", NULL,
	};
	uint64_t flags = 3;
	int verbose = 2;
	uint64_t jobs = 4;
	const char *output = "file";
	const char *color = "always";
	struct cli_entry ents[] = {
		CLI_FLAG("force", 'f', "force output", &flags, 1,
			 CLI_OPT_NEGATABLE),
		CLI_COUNT("verbose", 'v', "increase verbosity", &verbose, NULL,
			  CLI_OPT_NEGATABLE),
		CLI_NUMBER("jobs", 'j', "worker count", &jobs, NULL,
			   CLI_OPT_NEGATABLE),
		CLI_STRING("output", 'o', "output file", &output, NULL,
			   CLI_OPT_NEGATABLE, "path"),
		CLI_CHOICE("color", 0, "color mode", &color, colors,
			   CLI_OPT_NEGATABLE),
		CLI_END(),
	};

	tap->description = "negatable options clear their targets";

	expect_args(argv, ents, 0, 0);
	ASSERT_EQ(flags, 2);
	ASSERT_EQ(verbose, 0);
	ASSERT_EQ(jobs, 0);
	ASSERT_NULL(output);
	ASSERT_NULL(color);
	return 0;
}

TEST_DEFINE_POINT(cli_weak_arg)
{
	const char *number[] = { "prog", "--jobs", "file", NULL };
	const char *string[] = { "prog", "-o", "file", NULL };
	const char *choice[] = { "prog", "--color=always", NULL };
	const char *choice_def[] = { "prog", "--color", NULL };
	uint64_t jobs = 1;
	const char *output = "old";
	const char *color = NULL;
	struct cli_entry ents[] = {
		CLI_NUMBER("jobs", 'j', "worker count", &jobs, "4",
			   CLI_OPT_WEAK_ARG),
		CLI_STRING("output", 'o', "output file", &output, NULL,
			   CLI_OPT_WEAK_ARG),
		CLI_CHOICE("color", 0, "color mode", &color, colors,
			   CLI_OPT_WEAK_ARG),
		CLI_END(),
	};

	tap->description = "CLI_OPT_WEAK_ARG only consumes attached values";

	expect_args(number, ents, 0, 1);
	ASSERT_EQ(jobs, 4);
	ASSERT_STREQ(number[0], "file");
	expect_args(string, ents, 0, 1);
	ASSERT_NULL(output);
	ASSERT_STREQ(string[0], "file");
	expect_args(choice, ents, 0, 0);
	ASSERT_STREQ(color, "always");
	expect_args(choice_def, ents, 0, 0);
	ASSERT_STREQ(color, "auto");
	return 0;
}

TEST_DEFINE_POINT(cli_mode)
{
	const char *argv[] = { "prog", "--png", "-p", NULL };
	int mode = 0;
	struct cli_entry ents[] = {
		CLI_MODE("png", 'p', "use PNG", &mode, 1),
		CLI_MODE("gif", 'g', "use GIF", &mode, 2),
		CLI_END(),
	};

	tap->description = "the same mode can be selected twice";

	expect_args(argv, ents, 0, 0);
	ASSERT_EQ(mode, 1);
	return 0;
}

TEST_DEFINE_POINT(cli_end_options)
{
	const char *argv[] = { "prog", "one", "-v", "--", "-v", "two", NULL };
	int verbose = 0;
	struct cli_entry ents[] = {
		CLI_COUNT("verbose", 'v', "increase verbosity", &verbose),
		CLI_END(),
	};

	tap->description = "cli_parse returns all arguments after --";

	expect_args(argv, ents, 0, 3);
	ASSERT_EQ(verbose, 1);
	ASSERT_STREQ(argv[0], "one");
	ASSERT_STREQ(argv[1], "-v");
	ASSERT_STREQ(argv[2], "two");
	return 0;
}

TEST_DEFINE_POINT(cli_stop_operand)
{
	const char *argv[] = { "prog", "-v", "file", "-v", NULL };
	int verbose = 0;
	struct cli_entry ents[] = {
		CLI_COUNT("verbose", 'v', "increase verbosity", &verbose),
		CLI_END(),
	};

	tap->description = "CLI_STOP_OPERAND stops at the first operand";

	expect_args(argv, ents, CLI_STOP_OPERAND, 2);
	ASSERT_EQ(verbose, 1);
	ASSERT_STREQ(argv[0], "file");
	ASSERT_STREQ(argv[1], "-v");
	return 0;
}

TEST_DEFINE_POINT(cli_keep_unknown_flag)
{
	const char *argv[] = { "prog", "-vxv", "-v", NULL };
	int verbose = 0;
	struct cli_entry ents[] = {
		CLI_COUNT("verbose", 'v', "increase verbosity", &verbose),
		CLI_END(),
	};

	tap->description = "CLI_KEEP_UNKNOWN preserves unknown flags and continues";

	expect_args(argv, ents, CLI_KEEP_UNKNOWN, 1);
	ASSERT_EQ(verbose, 2);
	ASSERT_STREQ(argv[0], "-xv");
	return 0;
}

TEST_DEFINE_POINT(cli_keep_unknown_option)
{
	const char *argv[] = { "prog", "--ver", "--verbose", NULL };
	int verbose = 0;
	struct cli_entry ents[] = {
		CLI_COUNT("verbose", 'v', "increase verbosity", &verbose),
		CLI_END(),
	};

	tap->description = "CLI_KEEP_UNKNOWN disables abbreviation and continues";

	expect_args(argv, ents, CLI_KEEP_UNKNOWN, 1);
	ASSERT_EQ(verbose, 1);
	ASSERT_STREQ(argv[0], "--ver");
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

TEST_DEFINE_POINT(cli_command)
{
	const char *argv[] = { "prog", "-v", "play", "-v", "file", NULL };
	int (*cmd)(int argc, const char **argv) = NULL;
	int verbose = 0;
	struct cli_entry ents[] = {
		CLI_COUNT("verbose", 'v', "increase verbosity", &verbose),
		CLI_CMD("stat", "show status", &cmd, cmd_stat),
		CLI_CMD("play", "play image", &cmd, cmd_play),
		CLI_END(),
	};

	tap->description = "cli_parse keeps the command and its arguments";

	expect_args(argv, ents, 0, 3);
	ASSERT_TRUE(cmd == cmd_play);
	ASSERT_EQ(verbose, 1);
	ASSERT_STREQ(argv[0], "play");
	ASSERT_STREQ(argv[1], "-v");
	ASSERT_STREQ(argv[2], "file");
	return 0;
}

TEST_DEFINE_POINT(cli_weak_cmd)
{
	const char *argv[] = { "prog", "--png", "file", NULL };
	int (*cmd)(int argc, const char **argv) = cmd_play;
	struct cli_entry ents[] = {
		CLI_CMD("stat", "show status", &cmd, cmd_stat),
		CLI_CMD("play", "play image", &cmd, cmd_play),
		CLI_END(),
	};

	tap->description = "CLI_WEAK_CMD inserts the default command";

	expect_args(argv, ents, CLI_WEAK_CMD, 3);
	ASSERT_TRUE(cmd == cmd_play);
	ASSERT_STREQ(argv[0], "play");
	ASSERT_STREQ(argv[1], "--png");
	ASSERT_STREQ(argv[2], "file");
	return 0;
}

TEST_DEFINE_POINT(cli_weak_cmd_operand)
{
	const char *argv[] = { "prog", "file", "-v", "stat", NULL };
	int (*cmd)(int argc, const char **argv) = cmd_play;
	int verbose = 0;
	struct cli_entry ents[] = {
		CLI_COUNT("verbose", 'v', "increase verbosity", &verbose),
		CLI_CMD("stat", "show status", &cmd, cmd_stat),
		CLI_CMD("play", "play image", &cmd, cmd_play),
		CLI_END(),
	};

	tap->description = "CLI_WEAK_CMD stops at the first unknown operand";

	expect_args(argv, ents, CLI_WEAK_CMD, 4);
	ASSERT_TRUE(cmd == cmd_play);
	ASSERT_EQ(verbose, 0);
	ASSERT_STREQ(argv[0], "play");
	ASSERT_STREQ(argv[1], "file");
	ASSERT_STREQ(argv[2], "-v");
	ASSERT_STREQ(argv[3], "stat");
	return 0;
}

TEST_DEFINE_POINT(cli_weak_cmd_flag_split)
{
	const char *argv[] = { "prog", "-vx", "file", NULL };
	int (*cmd)(int argc, const char **argv) = cmd_play;
	int verbose = 0;
	struct cli_entry ents[] = {
		CLI_COUNT("verbose", 'v', "increase verbosity", &verbose),
		CLI_CMD("stat", "show status", &cmd, cmd_stat),
		CLI_CMD("play", "play image", &cmd, cmd_play),
		CLI_END(),
	};

	tap->description = "CLI_WEAK_CMD emits split unknown flags after default";

	expect_args(argv, ents, CLI_WEAK_CMD, 3);
	ASSERT_TRUE(cmd == cmd_play);
	ASSERT_EQ(verbose, 1);
	ASSERT_STREQ(argv[0], "play");
	ASSERT_STREQ(argv[1], "-x");
	ASSERT_STREQ(argv[2], "file");
	return 0;
}

TEST_DEFINE_POINT(cli_weak_cmd_dashdash)
{
	const char *argv[] = { "prog", "--", "-x", NULL };
	int (*cmd)(int argc, const char **argv) = cmd_play;
	struct cli_entry ents[] = {
		CLI_CMD("stat", "show status", &cmd, cmd_stat),
		CLI_CMD("play", "play image", &cmd, cmd_play),
		CLI_END(),
	};

	tap->description = "CLI_WEAK_CMD preserves -- for the default command";

	expect_args(argv, ents, CLI_WEAK_CMD, 3);
	ASSERT_TRUE(cmd == cmd_play);
	ASSERT_STREQ(argv[0], "play");
	ASSERT_STREQ(argv[1], "--");
	ASSERT_STREQ(argv[2], "-x");
	return 0;
}

static int parse_status(int argc, const char **argv, struct cli_entry *ents,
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

		cli_parse(argc, argv, ents, usage, flags);
		_exit(127);
	}

	waited = waitpid(pid, &status, 0);
	ASSERT_EQ(waited, pid);

	exited = WIFEXITED(status);
	ASSERT_TRUE(exited);
	return WEXITSTATUS(status);
}

TEST_DEFINE_POINT(cli_help)
{
	const char *flag[] = { "prog", "-h", NULL };
	const char *option[] = { "prog", "--help", NULL };
	const char *cluster[] = { "prog", "-vh", NULL };
	int verbose = 0;
	struct cli_entry ents[] = {
		CLI_GROUP("Options"),
		CLI_COUNT("verbose", 'v', "increase verbosity", &verbose),
		CLI_END(),
	};
	int status;

	tap->description = "cli_parse exits with zero for help";

	status = parse_status(2, flag, ents, 0);
	ASSERT_EQ(status, 0);

	status = parse_status(2, option, ents, 0);
	ASSERT_EQ(status, 0);

	status = parse_status(2, cluster, ents, 0);
	ASSERT_EQ(status, 0);
	return 0;
}

TEST_DEFINE_POINT(cli_not_negatable)
{
	const char *argv[] = { "prog", "--no-verbose", NULL };
	int verbose = 2;
	struct cli_entry ents[] = {
		CLI_COUNT("verbose", 'v', "increase verbosity", &verbose),
		CLI_END(),
	};
	int status;

	tap->description = "cli_parse rejects negating options without CLI_OPT_NEGATABLE";

	status = parse_status(2, argv, ents, 0);
	ASSERT_EQ(status, 128);
	return 0;
}

TEST_DEFINE_POINT(cli_no_operand)
{
	const char *plain[] = { "prog", "file", NULL };
	const char *dashed[] = { "prog", "--", "file", NULL };
	struct cli_entry ents[] = { CLI_END() };
	int status;

	tap->description = "CLI_NO_OPERAND rejects operands even after --";

	status = parse_status(2, plain, ents, CLI_NO_OPERAND);
	ASSERT_EQ(status, 128);

	status = parse_status(3, dashed, ents, CLI_NO_OPERAND);
	ASSERT_EQ(status, 128);
	return 0;
}

TEST_DEFINE_POINT(cli_invalid_empty_option)
{
	const char *eq[] = { "prog", "--=", NULL };
	const char *no[] = { "prog", "--no-", NULL };
	const char *no_eq[] = { "prog", "--no-=", NULL };
	struct cli_entry ents[] = { CLI_END() };
	int status;

	tap->description = "cli_parse rejects empty option names";

	status = parse_status(2, eq, ents, 0);
	ASSERT_EQ(status, 128);

	status = parse_status(2, no, ents, 0);
	ASSERT_EQ(status, 128);

	status = parse_status(2, no_eq, ents, 0);
	ASSERT_EQ(status, 128);
	return 0;
}

TEST_DEFINE_POINT(cli_unknown_command)
{
	const char *argv[] = { "prog", "stop", NULL };
	int (*cmd)(int argc, const char **argv) = NULL;
	struct cli_entry ents[] = {
		CLI_CMD("play", "play image", &cmd, cmd_play),
		CLI_END(),
	};
	int status;

	tap->description = "cli_parse rejects an unknown command";

	status = parse_status(2, argv, ents, 0);
	ASSERT_EQ(status, 128);
	return 0;
}

TEST_DEFINE_POINT(cli_ambiguous)
{
	const char *argv[] = { "prog", "--ver", NULL };
	int verbose = 0;
	int version = 0;
	struct cli_entry ents[] = {
		CLI_COUNT("verbose", 'v', "increase verbosity", &verbose),
		CLI_COUNT("version", 0, "show version", &version),
		CLI_END(),
	};
	int status;

	tap->description = "cli_parse rejects ambiguous abbreviations";

	status = parse_status(2, argv, ents, 0);
	ASSERT_EQ(status, 128);
	return 0;
}

TEST_DEFINE_POINT(cli_missing_value)
{
	const char *flag[] = { "prog", "-o", NULL };
	const char *option[] = { "prog", "--output", NULL };
	const char *output = NULL;
	struct cli_entry ents[] = {
		CLI_PATH("output", 'o', "output file", &output),
		CLI_END(),
	};
	int status;

	tap->description = "cli_parse rejects missing required values";

	status = parse_status(2, flag, ents, 0);
	ASSERT_EQ(status, 128);

	status = parse_status(2, option, ents, 0);
	ASSERT_EQ(status, 128);
	return 0;
}

TEST_DEFINE_POINT(cli_invalid_choice)
{
	const char *argv[] = { "prog", "--color=blue", NULL };
	const char *color = NULL;
	struct cli_entry ents[] = {
		CLI_CHOICE("color", 0, "color mode", &color, colors),
		CLI_END(),
	};
	int status;

	tap->description = "CLI_CHOICE rejects values outside the choices";

	status = parse_status(2, argv, ents, 0);
	ASSERT_EQ(status, 128);
	return 0;
}

TEST_DEFINE_POINT(cli_conflicting_modes)
{
	const char *argv[] = { "prog", "--png", "--gif", NULL };
	int mode = 0;
	struct cli_entry ents[] = {
		CLI_MODE("png", 'p', "use PNG", &mode, 1),
		CLI_MODE("gif", 'g', "use GIF", &mode, 2),
		CLI_END(),
	};
	int status;

	tap->description = "modes sharing a target are exclusive";

	status = parse_status(3, argv, ents, 0);
	ASSERT_EQ(status, 128);
	return 0;
}

TEST_DEFINE_POINT(cli_unexpected_value)
{
	const char *no_arg[] = { "prog", "--verbose=1", NULL };
	const char *negated[] = { "prog", "--no-force=1", NULL };
	int verbose = 0;
	uint64_t flags = 0;
	struct cli_entry ents[] = {
		CLI_COUNT("verbose", 'v', "increase verbosity", &verbose),
		CLI_FLAG("force", 'f', "force output", &flags, 1,
			 CLI_OPT_NEGATABLE),
		CLI_END(),
	};
	int status;

	tap->description = "cli_parse rejects values for no-arg and negated options";

	status = parse_status(2, no_arg, ents, 0);
	ASSERT_EQ(status, 128);

	status = parse_status(2, negated, ents, 0);
	ASSERT_EQ(status, 128);
	return 0;
}

TEST_DEFINE_POINT(cli_empty_attached_value)
{
	const char *argv[] = { "prog", "--name=", NULL };
	const char *name = "old";
	struct cli_entry ents[] = {
		CLI_STRING("name", 0, "name", &name, "default",
			   CLI_OPT_WEAK_ARG),
		CLI_END(),
	};

	tap->description = "an empty attached value assigns an empty string";

	expect_args(argv, ents, 0, 0);
	ASSERT_STREQ(name, "");
	return 0;
}

TEST_DEFINE_POINT(cli_invalid_number)
{
	const char *argv[] = { "prog", "--jobs=abc", NULL };
	uint64_t jobs = 0;
	struct cli_entry ents[] = {
		CLI_NUMBER("jobs", 'j', "worker count", &jobs),
		CLI_END(),
	};
	int status;

	tap->description = "CLI_NUMBER rejects non-numeric values";

	status = parse_status(2, argv, ents, 0);
	ASSERT_EQ(status, 128);
	return 0;
}

TEST_DEFINE_POINT(cli_exact_over_abbrev)
{
	const char *argv[] = { "prog", "--foo", NULL };
	int foo_bar = 0;
	int foo_baz = 0;
	int foo = 0;
	struct cli_entry ents[] = {
		CLI_COUNT("foo-bar", 0, "foo bar", &foo_bar),
		CLI_COUNT("foo-baz", 0, "foo baz", &foo_baz),
		CLI_COUNT("foo", 0, "foo", &foo),
		CLI_END(),
	};

	tap->description = "an exact option name overrides earlier prefixes";

	expect_args(argv, ents, 0, 0);
	ASSERT_EQ(foo_bar, 0);
	ASSERT_EQ(foo_baz, 0);
	ASSERT_EQ(foo, 1);
	return 0;
}

TEST_DEFINE_POINT(cli_negated_abbrev)
{
	const char *uniq[] = { "prog", "--no-col", NULL };
	const char *ambig[] = { "prog", "--no-f", NULL };
	const char *color = "always";
	uint64_t flags = 3;
	struct cli_entry ents[] = {
		CLI_FLAG("force", 'f', "force output", &flags, 1,
			 CLI_OPT_NEGATABLE),
		CLI_FLAG("follow", 0, "follow links", &flags, 2,
			 CLI_OPT_NEGATABLE),
		CLI_CHOICE("color", 0, "color mode", &color, colors,
			   CLI_OPT_NEGATABLE),
		CLI_END(),
	};
	int status;

	tap->description = "negated options support unique abbreviations";

	expect_args(uniq, ents, 0, 0);
	ASSERT_NULL(color);

	status = parse_status(2, ambig, ents, 0);
	ASSERT_EQ(status, 128);
	return 0;
}

TEST_DEFINE_POINT(cli_keep_unknown_first_flag)
{
	const char *argv[] = { "prog", "-xv", "-v", NULL };
	int verbose = 0;
	struct cli_entry ents[] = {
		CLI_COUNT("verbose", 'v', "increase verbosity", &verbose),
		CLI_END(),
	};

	tap->description = "CLI_KEEP_UNKNOWN keeps an unknown cluster intact";

	expect_args(argv, ents, CLI_KEEP_UNKNOWN, 1);
	ASSERT_EQ(verbose, 1);
	ASSERT_STREQ(argv[0], "-xv");
	return 0;
}

TEST_DEFINE_POINT(cli_weak_cmd_paths)
{
	const char *match[] = { "prog", "stat", "file", NULL };
	const char *empty[] = { "prog", NULL };
	const char *first_flag[] = { "prog", "-xv", "file", NULL };
	const char *abbrev[] = { "prog", "--ver", NULL };
	int (*cmd)(int argc, const char **argv);
	int verbose = 0;
	struct cli_entry ents[] = {
		CLI_COUNT("verbose", 'v', "increase verbosity", &verbose),
		CLI_CMD("stat", "show status", &cmd, cmd_stat),
		CLI_CMD("play", "play image", &cmd, cmd_play),
		CLI_END(),
	};

	tap->description = "CLI_WEAK_CMD handles match, empty, flag, and abbrev";

	cmd = cmd_play;
	expect_args(match, ents, CLI_WEAK_CMD, 2);
	ASSERT_TRUE(cmd == cmd_stat);
	ASSERT_STREQ(match[0], "stat");
	ASSERT_STREQ(match[1], "file");

	cmd = cmd_play;
	expect_args(empty, ents, CLI_WEAK_CMD, 1);
	ASSERT_TRUE(cmd == cmd_play);
	ASSERT_STREQ(empty[0], "play");

	cmd = cmd_play;
	expect_args(first_flag, ents, CLI_WEAK_CMD, 3);
	ASSERT_TRUE(cmd == cmd_play);
	ASSERT_EQ(verbose, 0);
	ASSERT_STREQ(first_flag[0], "play");
	ASSERT_STREQ(first_flag[1], "-xv");
	ASSERT_STREQ(first_flag[2], "file");

	cmd = cmd_play;
	expect_args(abbrev, ents, CLI_WEAK_CMD, 2);
	ASSERT_TRUE(cmd == cmd_play);
	ASSERT_EQ(verbose, 0);
	ASSERT_STREQ(abbrev[0], "play");
	ASSERT_STREQ(abbrev[1], "--ver");
	return 0;
}

TEST_DEFINE_POINT(cli_missing_command)
{
	const char *empty[] = { "prog", NULL };
	const char *with_opt[] = { "prog", "-v", NULL };
	const char *dashdash[] = { "prog", "--", NULL };
	int (*cmd)(int argc, const char **argv) = NULL;
	int verbose = 0;
	struct cli_entry ents[] = {
		CLI_COUNT("verbose", 'v', "increase verbosity", &verbose),
		CLI_CMD("play", "play image", &cmd, cmd_play),
		CLI_END(),
	};
	int status;

	tap->description = "missing command exits zero only without arguments";

	status = parse_status(1, empty, ents, 0);
	ASSERT_EQ(status, 0);

	status = parse_status(2, with_opt, ents, 0);
	ASSERT_EQ(status, 1);

	status = parse_status(2, dashdash, ents, 0);
	ASSERT_EQ(status, 1);
	return 0;
}

TEST_DEFINE_POINT(cli_override_help)
{
	const char *argv[] = { "prog", "-h", NULL };
	int human = 0;
	struct cli_entry ents[] = {
		CLI_COUNT("human", 'h', "human readable", &human),
		CLI_END(),
	};

	tap->description = "caller -h entry overrides CLI_ENTRY_HELP";

	expect_args(argv, ents, 0, 0);
	ASSERT_EQ(human, 1);
	return 0;
}
