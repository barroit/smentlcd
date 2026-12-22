.. SPDX-License-Identifier: GPL-3.0-or-later

================
Argument Parsing
================

include/cli.h parses command line arguments in-place.

The parser consumes known options and flags, and may select a command. Remaining
arguments are written back to argv and terminated with NULL.

The caller owns all target storage. Flag, count, number, string, choice, and
mode targets must be initialized before calling cli_parse(). The parser updates
target objects but doesn't automatically initialize them.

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

An operand doesn't begin with ``-``, or is a lone ``-``::

	file
	add
	origin/main
	-

Parsing Flow
============

The parser walks argv[1..] from left to right.

argv[0] must contain the command name for the current parsing pass. The parser
appends it to the diagnostic path.

Example diagnostic path after nested parsing::

	prog add

Known options and flags are applied immediately. Operands are retained,
rejected, or used for command lookup, depending on the parser flags and whether
command entries exist.

cli_parse() reuses argv for output. Output arguments start at argv[0].

Command Selection
=================

When command entries exist, the parser matches the first operand against command
names.

The selected command remains in the output argv so the next parsing pass can use
it as argv[0].

Without CLI_WEAK_CMD, an unknown command terminates the process with an error,
and a missing command prints usage and exits. Command entries without
CLI_WEAK_CMD can't be combined with CLI_NO_OPERAND, CLI_STOP_OPERAND, or
CLI_KEEP_UNKNOWN.

With CLI_WEAK_CMD, the command target must be initialized to the default command
function pointer before parsing. If no command is selected, the parser inserts
the default command's name at argv[0].

CLI_WEAK_CMD disables option abbreviation and stops immediately on the first
unknown option, unknown flag, or unknown operand, leaving the remaining tail
untouched for the default command. For an unknown flag inside a cluster,
preceding flags are applied and the remaining tail is emitted after the default
command name.

For example, with "add" as a valid command and status as the default::

	prog add -x
		=> command 'add' selected
		=> argv: add -x

	prog file -v add
		=> stopped at 'file'
		=> argv: status file -v add

	prog -vx file
		=> -v applied, stopped at -x
		=> argv: status -x file

CLI_WEAK_CMD can't be combined with CLI_NO_OPERAND or CLI_STOP_OPERAND.

Entry Matching
==============

An entry may provide an option form, a flag form, or both. A NULL name disables
the option form. A zero alias disables the flag form.

Option names may be abbreviated if the abbreviation uniquely identifies an
option. Ambiguous abbreviations are rejected. An exact match overrides earlier
prefix matches. Option abbreviation is disabled when CLI_WEAK_CMD or
CLI_KEEP_UNKNOWN is set.

For options, the text before "=" is used for matching. The text after "=" is the
value.

Option Negation
===============

Options don't accept ``--no-name`` unless CLI_OPT_NEGATABLE is set.

Options are declared positively, without declared "no-" inversion or
``--no-no-name`` syntax. With CLI_OPT_NEGATABLE, ``--no-name`` applies the reset
operation, which doesn't restore the caller's initial value and depends on the
entry type.

Negating an option without CLI_OPT_NEGATABLE matches it and terminates with an
error. ``--=``, ``--no-``, and ``--no-=`` are rejected as invalid options.
Bare ``--n`` and ``--no`` don't abbreviate the "no-" prefix itself.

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

For required values, the parser greedily consumes the next argument if no value
is attached, even if it looks like another option or flag.

With CLI_OPT_WEAK_ARG, only an attached value (via "=" for options or remaining
characters for flags) is consumed. If no value is attached, the parser uses the
entry default and leaves the next argument untouched. An empty attached value
such as ``--name=`` passes an empty string.

Examples::

	--mode --verbose
		=> mode's value is "--verbose"

	-m -v
		=> m's value is "-v"

Unknown Arguments
=================

With CLI_KEEP_UNKNOWN, unknown options and flags are written to the output argv
and parsing continues. Option abbreviation is disabled.

CLI_KEEP_UNKNOWN can't be combined with CLI_NO_OPERAND, CLI_STOP_OPERAND, or
command entries without CLI_WEAK_CMD. When combined with CLI_WEAK_CMD,
CLI_WEAK_CMD takes precedence and stops immediately.

For an unknown flag inside a cluster, previously recognized flags are applied,
and the remaining cluster is emitted as a new flag argument. If the first flag
character is unknown, the original token is emitted without copying.

For example, if ``-a`` is known and ``-b`` is unknown, ``-ab`` applies ``-a``
and emits ``-b``.

End of Options
==============

``--`` stops option and flag parsing.

Remaining arguments are returned in the output argv. Under CLI_WEAK_CMD, ``--``
is preserved for the default command's parsing pass. Without CLI_WEAK_CMD,
``--`` is consumed.

In command mode without CLI_WEAK_CMD, ``--`` prints an error and usage to stderr
and exits non-zero. CLI_NO_OPERAND checks the final remaining argument count, so
``--`` can't bypass it.

Help
====

CLI_END() appends a CLI_ENTRY_HELP entry (``-h``, ``--help``) before
CLI_ENTRY_END, so help appears in usage output and uses normal option and flag
dispatch. An earlier caller entry using ``-h`` overrides it.

Usage lines and entries are formatted with command forms, flag forms, option
forms, value hints, and help text. Wrapping reads COLUMNS or the terminal width,
caps at 80 columns, disables wrapping below 48 columns, and dynamically aligns
synopsis columns up to half the line width.

Differences from git.git
========================

The parser follows most of git's parse-options behavior, including long and
short option syntax, greedy required values, attached-only optional values,
prefix abbreviation, bare ``-`` as an operand, unknown-option passthrough,
optional subcommand dispatch, mid-cluster flag splitting, exclusive modes, and
up-front flag validation.

Intentional differences from git's parse-options include:

- Option negation is opt-in via CLI_OPT_NEGATABLE, without declared "no-"
  inversion or ``--no-no-name`` syntax. git keeps those mainly as historical
  baggage for options originally named with a leading "no-".
- Bare ``--n`` and ``--no`` don't abbreviate the "no-" prefix itself.
- Empty option names (``--=``, ``--no-``, and ``--no-=``) are rejected
  explicitly.
- CLI_WEAK_CMD stops immediately on unknown options, flags, or operands,
  preserves ``--``, and inserts the default command name at argv[0].
- Help is a CLI_ENTRY_HELP entry appended by CLI_END(), so it appears in usage
  output.
- Choice validation (CLI_ENTRY_CHOICE), CLI_NO_OPERAND, 64-bit-only integers,
  dynamic synopsis alignment, terminal-width wrapping, and diagnostic path
  accumulation are cred extensions.
- Option aliases, numeric short options, dashless options, one-shot parsing,
  typo suggestions, completion helpers, ``--end-of-options``, ``--help-all``,
  and integer k/m/g suffixes aren't implemented.

Examples
========

See t/unit/cli.c for additional usage examples.

Options and Operands
--------------------

The following example parses flags, counters, numbers, file paths, validated
strings, and mutually exclusive modes before processing remaining operands:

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
		uint64_t jobs = 1;
		const char *output = NULL;
		const char *color = "auto";
		int fmt = FMT_TEXT;

		struct cli_entry ents[] = {
			CLI_GROUP("General options:"),
			CLI_FLAG("force", 'f', "overwrite existing output",
				 &flags, OPT_FORCE),
			CLI_COUNT("verbose", 'v', "increase verbosity",
				  &verbose),
			CLI_NUMBER("jobs", 'j', "worker count", &jobs, "4",
				   CLI_OPT_WEAK_ARG),
			CLI_PATH("output", 'o', "output file", &output),
			CLI_CHOICE("color", 0, "color mode", &color, colors,
				   CLI_OPT_WEAK_ARG),
			CLI_GROUP("Format options:"),
			CLI_MODE("text", 0, "format as text", &fmt, FMT_TEXT),
			CLI_MODE("json", 0, "format as JSON", &fmt, FMT_JSON),
			CLI_END(),
		};

		argc = cli_parse(argc, argv, ents, usage, 0);

		for (int i = 0; i < argc; i++)
			process_file(argv[i]);

		return 0;
	}

Command Dispatch
----------------

The following example dispatches subcommands with a default command using
CLI_WEAK_CMD and forwards remaining arguments to the selected handler:

.. code-block:: c

	static const char *usage[] = {
		"prog [<options>] [<command>] [<args>]",
		NULL,
	};

	int cmd_main(int argc, const char **argv)
	{
		int verbose = 0;
		int (*cmd)(int argc, const char **argv) = cmd_status;

		struct cli_entry ents[] = {
			CLI_COUNT("verbose", 'v', "increase verbosity",
				  &verbose),
			CLI_GROUP("Commands:"),
			CLI_CMD("add", "add entries", &cmd, cmd_add),
			CLI_CMD("status", "show status", &cmd, cmd_status),
			CLI_END(),
		};

		argc = cli_parse(argc, argv, ents, usage, CLI_WEAK_CMD);

		return cmd(argc, argv);
	}

API Reference
=============

.. kernel-doc:: /include/cli.h
