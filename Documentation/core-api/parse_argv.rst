.. SPDX-License-Identifier: GPL-3.0-or-later

================
Argument Parsing
================

include/parse_argv.h parses command line arguments in-place.

The parser consumes known options and flags, and may select a command. Remaining
arguments are written back to argv and terminated with NULL.

The caller owns all target storage. Flag, count, number, string, pick, and
command mode targets must be initialized before calling pa_parse_args(). The
parser updates target objects but doesn't automatically initialize them.

Argument Syntax
===============

An option begins with ``--``::

	--name
	--name=value
	--no-name

A flag begins with a single ``-``::

	-x
	-abc
	-xvalue

In ``-abc``, "a", "b", and "c" are processed individually unless a flag takes a
value. A value-taking flag consumes the rest of the string.

A bare argument doesn't begin with ``-``::

	file
	add
	origin/main

Parsing Flow
============

The parser walks argv[1..] from left to right.

argv[0] must contain the command name for the current parsing pass. The parser
appends it to the diagnostic path.

Example diagnostic path after nested parsing::

	prog add

Known options and flags are applied immediately. Bare arguments are retained,
rejected, or used for command lookup, depending on the parser flags and
command-selection state.

pa_parse_args() reuses argv for output. Output arguments start at argv[0].

Command Selection
=================

When command entries exist, the parser matches eligible bare arguments against
command names.

The selected command remains in the output argv so the next parsing pass can use
it as argv[0].

Without PA_LAX_CMD, an unknown command terminates the process with an error, and
a missing command prints usage and exits.

With PA_LAX_CMD, ``*cmd_val`` must be initialized to the default command's
cmd_fn before parsing. If no command is selected, the parser inserts the default
command at argv[0].

PA_LAX_CMD also enables PA_STOP_UNKNOWN so the default command can parse its own
options and flags later.

With PA_LAX_CMD, an unknown bare argument closes command lookup. Later options
and flags are still parsed, while subsequent bare arguments are returned as
operands.

For example, with "add" as a valid command and status as the default::

	prog add -x
		=> command 'add' selected
		=> argv: add -x

	prog file add -x
		=> command lookup closed at 'file'
		=> argv: status file add -x

	prog file --verbose add
		=> command lookup closed at 'file'
		=> --verbose parsed
		=> argv: status file add

Entry Matching
==============

An entry may provide an option form, a flag form, or both. A NULL name disables
the option form. A zero alias disables the flag form.

Option names may be abbreviated if the abbreviation uniquely identifies an
option. Ambiguous abbreviations are rejected.

For options, the text before "=" is used for matching. The text after "=" is the
value.

Option Negation
===============

Unless PA_OPT_NO_NEG is set, options accept ``--no-name`` form.

For ordinary option names, this applies the unset operation. For names already
starting with "no-", the unset state is inverted.

The unset operation doesn't restore the caller's initial value. Its behavior
depends on the entry type.

``--no`` is also a valid prefix and may be ambiguous when multiple negatable
options exist. ``--no-`` is rejected as an invalid option.

Values
======

Options accept values in either form::

	--name=value
	--name value

Flags accept values in either form::

	-nvalue
	-n value

For flag clusters, a value-taking flag consumes the remaining characters. For
example, ``-ofile`` assigns "file" to ``-o``.

For value-taking options and flags, the parser greedily consumes the next
argument if no value is attached (via "=" for options), even if it looks like
another option or flag.

With PA_OPT_LAX_ARG, the value is optional. If no value is found, the parser
uses the entry default.

Examples::

	--mode --verbose
		=> mode's value is "--verbose"

	-m -v
		=> m's value is "-v"

Unknown Arguments
=================

With PA_STOP_UNKNOWN, parsing stops at an unknown option or flag instead of
terminating with an error.

Bare ``-`` is treated as an unknown flag and returned in the output argv.

For an unknown flag inside a cluster, previously recognized flags are applied,
and the remaining cluster is returned as a new flag argument.

For example, if ``-a`` is known and ``-b`` is unknown, ``-ab`` applies ``-a``
and returns ``-b``.

End of Options
==============

``--`` stops option and flag parsing.

All remaining arguments are returned in the output argv. In command mode
without PA_LAX_CMD, ``--`` prints usage and exits with an error instead.

Help
====

``-h`` and ``--help`` print usage and exit.

Usage lines and entries are printed with command forms, flag forms, option
forms, value hints, and help text. Long text is wrapped.

Examples
========

Options and Operands
--------------------

The following example parses flags, counters, numbers, file paths, validated
strings, and mutually exclusive command modes before processing remaining
operands:

.. code-block:: c

	static const char *usage[] = {
		"prog [<options>] <file>...",
		NULL,
	};

	static const char *colors[] = {
		"auto", "always", "never", NULL,
	};

	int cmd_run(int argc, const char **argv)
	{
		uint64_t flags = 0;
		int verbose = 0;
		unsigned int jobs = 1;
		const char *output = NULL;
		const char *color = "auto";
		int fmt = FMT_TEXT;

		struct pa_opt opts[] = {
			PA_OPT_GROUP("General options:"),
			PA_OPT_FLAG("force", 'f', &flags, OPT_FORCE,
				    "overwrite existing output"),
			PA_OPT_COUNT("verbose", 'v', &verbose,
				     "increase verbosity"),
			PA_OPT_NUMBER_EF("jobs", 'j', &jobs, "4",
					 PA_OPT_LAX_ARG, "worker count"),
			PA_OPT_FILE("output", 'o', &output, "output file"),
			PA_OPT_PICK_F("color", 0, &color, colors,
				      PA_OPT_LAX_ARG, "color mode"),
			PA_OPT_GROUP("Format options:"),
			PA_OPT_CMDMODE("text", 0, &fmt, FMT_TEXT,
				       "format as text"),
			PA_OPT_CMDMODE("json", 0, &fmt, FMT_JSON,
				       "format as JSON"),
			PA_OPT_END(),
		};

		argc = pa_parse_args(argc, argv, opts, usage, 0);

		for (int i = 0; i < argc; i++)
			process_file(argv[i]);

		return 0;
	}

Command Dispatch
----------------

The following example dispatches subcommands with a default command using
PA_LAX_CMD and forwards remaining arguments to the selected handler:

.. code-block:: c

	static const char *usage[] = {
		"prog [<options>] [<command>] [<args>]",
		NULL,
	};

	int cmd_main(int argc, const char **argv)
	{
		int verbose = 0;
		pa_command_fn cmd = cmd_status;

		struct pa_opt opts[] = {
			PA_OPT_COUNT("verbose", 'v', &verbose,
				     "increase verbosity"),
			PA_OPT_GROUP("Commands:"),
			PA_OPT_CMD("add", &cmd, cmd_add, "add entries"),
			PA_OPT_CMD("status", &cmd, cmd_status, "show status"),
			PA_OPT_END(),
		};

		argc = pa_parse_args(argc, argv, opts, usage, PA_LAX_CMD);

		return cmd(argc, argv);
	}

API Reference
=============

.. kernel-doc:: /include/parse_argv.h
