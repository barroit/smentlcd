/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#ifndef CLI_H
#define CLI_H

#include <stddef.h>
#include <stdint.h>

#include "bits.h"
#include "compiler.h"
#include "cpp.h"

/**
 * macro CLI_NO_OPERAND - Reject remaining operands.
 *
 * Must not be combined with command entries or %CLI_KEEP_UNKNOWN.
 */
#define CLI_NO_OPERAND bits_at(0)

/**
 * macro CLI_STOP_OPERAND - Stop parsing at the first operand.
 *
 * Must not be combined with command entries or %CLI_KEEP_UNKNOWN.
 */
#define CLI_STOP_OPERAND bits_at(1)

/**
 * macro CLI_WEAK_CMD - Allow optional command selection.
 *
 * The default command target must be initialized before parsing. If no command
 * matches, the default command's name is placed at argv[0].
 *
 * Stops parsing on an unknown option, flag, or operand, leaves it unconsumed,
 * and disables option abbreviation. For an unknown flag inside a cluster,
 * preceding flags are applied and the remaining tail is emitted as a separate
 * argument.
 */
#define CLI_WEAK_CMD bits_at(2)

/**
 * macro CLI_KEEP_UNKNOWN - Preserve unknown options and flags as output.
 *
 * Disables option abbreviation. For an unknown flag inside a cluster, preceding
 * flags are applied and the remaining tail is emitted as a separate argument.
 *
 * Must not be combined with %CLI_NO_OPERAND, %CLI_STOP_OPERAND, or command
 * entries without %CLI_WEAK_CMD.
 */
#define CLI_KEEP_UNKNOWN bits_at(3)

/**
 * macro CLI_OPT_NO_ARG - Disallow an option value.
 */
#define CLI_OPT_NO_ARG bits_at(0)

/**
 * macro CLI_OPT_WEAK_ARG - Allow an optional value.
 */
#define CLI_OPT_WEAK_ARG bits_at(1)

/**
 * macro CLI_OPT_SIGNED - Parse a numeric entry as signed int64_t.
 */
#define CLI_OPT_SIGNED bits_at(2)

/**
 * macro CLI_OPT_NEGATABLE - Allow negating an option with --no-.
 */
#define CLI_OPT_NEGATABLE bits_at(3)

/**
 * enum cli_entry_type - Parser entry types.
 * @CLI_ENTRY_END: End of an entry array.
 * @CLI_ENTRY_GROUP: Group heading entry.
 * @CLI_ENTRY_CMD: Command entry.
 * @CLI_ENTRY_FLAG: Bitmask flag entry.
 * @CLI_ENTRY_COUNT: Counter entry.
 * @CLI_ENTRY_NUMBER: 64-bit integer entry.
 * @CLI_ENTRY_STRING: String entry.
 * @CLI_ENTRY_MODE: Mutually exclusive mode entry.
 * @CLI_ENTRY_CHOICE: Validated string choice entry.
 * @CLI_ENTRY_HELP: Help entry that prints usage and exits.
 */
enum cli_entry_type {
	CLI_ENTRY_END    = 0,
	CLI_ENTRY_GROUP  = bits_at(0),
	CLI_ENTRY_CMD    = bits_at(1),

	CLI_ENTRY_FLAG   = bits_at(2),
	CLI_ENTRY_COUNT  = bits_at(3),
	CLI_ENTRY_NUMBER = bits_at(4),
	CLI_ENTRY_STRING = bits_at(5),
	CLI_ENTRY_MODE   = bits_at(6),
	CLI_ENTRY_CHOICE = bits_at(7),

	CLI_ENTRY_HELP   = bits_at(63),
};

/**
 * struct cli_entry - Parser entry definition.
 * @type: Entry type.
 * @name: Long option, command, or group name. %NULL disables the long option
 *        form.
 * @alias: Short flag character. Zero disables the flag form.
 * @dst: Pointer to the target object.
 * @data: Entry-specific value such as a mask, default value, mode value,
 *        command pointer, or choices array.
 * @flags: Option behavior flags.
 * @help: Help text displayed in usage output.
 * @hint: Value placeholder displayed in usage output.
 */
struct cli_entry {
	enum cli_entry_type type;
	const char *name;
	char alias;

	void *dst;
	const void *data;

	uint64_t flags;

	const char *help;
	const char *hint;
};

/**
 * macro CLI_END - Terminate an entry array.
 *
 * Prepends a -h / --help %CLI_ENTRY_HELP entry before the %CLI_ENTRY_END
 * sentinel. The help entry prints usage to stdout and exits with status zero.
 */
#define CLI_END()						\
	__cli_entry_opt_no_arg(CLI_ENTRY_HELP, "help", 'h',	\
			       "show help message"),		\
	{ .type = CLI_ENTRY_END }

/**
 * macro CLI_GROUP - Add a group heading entry.
 * @__name: Group heading text.
 *
 * Only affects usage output and isn't used during parsing. Prints @__name on
 * its own line, preceded by a blank line unless it's the first entry.
 */
#define CLI_GROUP(__name) { .type = CLI_ENTRY_GROUP, .name = __name }

/**
 * macro CLI_CMD - Add a command entry.
 * @__name: Command name.
 * @__help: Help text.
 * @__out: Pointer to the selected command handler variable.
 * @__fn: Command handler function.
 */
#define CLI_CMD(__name, __help, __out, __fn) {	\
	.type = CLI_ENTRY_CMD,			\
	.name = __name,				\
	.help = __help,				\
	.dst  = __out,				\
	.data = &(__fn),			\
}

/**
 * macro CLI_FLAG - Add a bitmask flag entry.
 * @name: Long option name, or %NULL.
 * @alias: Short flag character, or 0.
 * @help: Help text.
 * @dst: Pointer to a uint64_t target.
 * @mask: Bitmask to apply.
 * @...: Optional option behavior flags.
 *
 * Sets the bits in @mask, or clears them when negated with --no-.
 */
#define CLI_FLAG(name, alias, help, dst, mask, ...) \
	__cli_entry_opt_no_arg(CLI_ENTRY_FLAG, name, alias, help, dst, mask, \
			       ##__VA_ARGS__)

/**
 * macro CLI_COUNT - Add a counter entry.
 * @name: Long option name, or %NULL.
 * @alias: Short flag character, or 0.
 * @help: Help text.
 * @dst: Pointer to an int target.
 * @...: Optional unused data argument followed by option behavior flags.
 *
 * Increments the target by one, or resets it to zero when negated with --no-.
 */
#define CLI_COUNT(name, alias, help, dst, ...) \
	__cli_entry_opt_no_arg(CLI_ENTRY_COUNT, name, alias, help, dst, \
			       ##__VA_ARGS__)

/**
 * macro CLI_NUMBER - Add a 64-bit integer entry.
 * @name: Long option name, or %NULL.
 * @alias: Short flag character, or 0.
 * @help: Help text.
 * @dst: Pointer to a uint64_t target, or int64_t with %CLI_OPT_SIGNED.
 * @...: Optional default string, option behavior flags, and value hint.
 *
 * Parses integer values with base auto-detection. With %CLI_OPT_WEAK_ARG, the
 * default string must be non-%NULL and is parsed when no value is supplied.
 * Resets the target to zero when negated with --no-. %CLI_OPT_NO_ARG isn't
 * allowed.
 */
#define CLI_NUMBER(name, alias, help, dst, ...) \
	__cli_entry_opt(CLI_ENTRY_NUMBER, name, alias, help, dst, ##__VA_ARGS__)

/**
 * macro CLI_PATH - Add a string entry with a "path" value hint.
 * @name: Long option name, or %NULL.
 * @alias: Short flag character, or 0.
 * @help: Help text.
 * @dst: Pointer to a const char * target.
 */
#define CLI_PATH(name, alias, help, dst) \
	CLI_STRING(name, alias, help, dst, NULL, 0, "path")

/**
 * macro CLI_STRING - Add a string entry.
 * @name: Long option name, or %NULL.
 * @alias: Short flag character, or 0.
 * @help: Help text.
 * @dst: Pointer to a const char * target.
 * @...: Optional default string, option behavior flags, and value hint.
 *
 * Assigns the supplied string, or the default string when omitted with
 * %CLI_OPT_WEAK_ARG. Sets the target to %NULL when negated with --no-.
 * %CLI_OPT_NO_ARG isn't allowed.
 */
#define CLI_STRING(name, alias, help, dst, ...) \
	__cli_entry_opt(CLI_ENTRY_STRING, name, alias, help, dst, ##__VA_ARGS__)

/**
 * macro CLI_MODE - Add a mutually exclusive mode entry.
 * @name: Long option name, or %NULL.
 * @alias: Short flag character, or 0.
 * @help: Help text.
 * @dst: Pointer to an int target.
 * @mode: Mode value assigned to the target.
 *
 * Mode entries sharing @dst are mutually exclusive and terminate with an error
 * if combined. Repeating the same entry is allowed.
 */
#define CLI_MODE(name, alias, help, dst, mode) \
	__cli_entry_opt_no_arg(CLI_ENTRY_MODE, name, alias, help, dst, mode)

/**
 * macro CLI_CHOICE - Add a validated string entry.
 * @name: Long option name, or %NULL.
 * @alias: Short flag character, or 0.
 * @help: Help text.
 * @dst: Pointer to a const char * target.
 * @choices: %NULL-terminated array of accepted strings.
 * @...: Optional option behavior flags and value hint (defaults to "choice").
 *
 * Requires the supplied string to match an element of @choices. With
 * %CLI_OPT_WEAK_ARG, selects the first element when no value is supplied. Sets
 * the target to %NULL when negated with --no-. %CLI_OPT_NO_ARG isn't allowed.
 */
#define CLI_CHOICE(name, alias, help, dst, choices, ...) \
	__cli_choice(name, alias, help, dst, choices, ##__VA_ARGS__)
#define __cli_choice(...) __cli_entry_opt(CALL(__cli_choice_, __VA_ARGS__))
#define __cli_choice_5(...) __cli_choice_6(__VA_ARGS__, 0)
#define __cli_choice_6(...) __cli_choice_7(__VA_ARGS__, "choice")
#define __cli_choice_7(name, alias, help, dst, choices, flags, hint) \
	CLI_ENTRY_CHOICE, name, alias, help, dst, choices, flags, hint

#define __cli_entry_opt_no_arg(...) \
	__cli_entry_opt(CALL(__cli_entry_opt_no_arg_, __VA_ARGS__))
#define __cli_entry_opt_no_arg_4(...) \
	__cli_entry_opt_no_arg_5(__VA_ARGS__, NULL)
#define __cli_entry_opt_no_arg_5(...) \
	__cli_entry_opt_no_arg_6(__VA_ARGS__, NULL)
#define __cli_entry_opt_no_arg_6(...) __cli_entry_opt_no_arg_7(__VA_ARGS__, 0)
#define __cli_entry_opt_no_arg_7(type, name, alias, help, dst, data, flags) \
	type, name, alias, help, dst, data, CLI_OPT_NO_ARG | (flags)

/*
 * Some callers pass a single macro invocation that expands to a list of
 * arguments, e.g. __cli_entry_opt(CALL(__cli_choice_, ...)).
 *
 * Use plain __VA_ARGS__ here so the preprocessor expands the inner CALL()
 * before the outer CALL() selects an initializer by argument count.
 * CALL() already forwards its arguments with ##__VA_ARGS__. Adding ##
 * here too would leave the inner CALL() unexpanded because the preprocessor
 * disables CALL() while rescanning its replacement list.
 */
#define __cli_entry_opt(...) CALL(__cli_entry_opt_, __VA_ARGS__)
#define __cli_entry_opt_5(...) __cli_entry_opt_6(__VA_ARGS__, NULL)
#define __cli_entry_opt_6(...) __cli_entry_opt_7(__VA_ARGS__, 0)
#define __cli_entry_opt_7(...) __cli_entry_opt_8(__VA_ARGS__, NULL)
#define __cli_entry_opt_8(__type, __name, __alias, __help, __out,	\
			  __data, __flags, __hint) {			\
	.type  = __type,						\
	.name  = __name,						\
	.alias = __alias,						\
	.help  = __help,						\
	.dst   = __out,							\
	.data  = (const void *)((uint64_t)(__data) +			\
				assert_same_size(uint64_t, void *)),	\
	.flags = (__flags) + __cli_entry_opt_no_abuse(__type, __flags),	\
	.hint  = __hint,						\
}

#define __cli_entry_opt_no_abuse(type, flags)		\
	cc_bug_on_zero(type == CLI_ENTRY_NUMBER &&	\
		       ((flags) & CLI_OPT_NO_ARG)) +	\
	cc_bug_on_zero(type == CLI_ENTRY_STRING &&	\
		       ((flags) & CLI_OPT_NO_ARG)) +	\
	cc_bug_on_zero(type == CLI_ENTRY_CHOICE &&	\
		       ((flags) & CLI_OPT_NO_ARG))

/**
 * cli_parse() - Parse command line arguments in-place.
 * @argc: Number of input arguments.
 * @argv: Argument vector used for input and output.
 * @ents: Entry array terminated by CLI_END().
 * @usage: %NULL-terminated array of usage lines.
 * @flags: Parser behavior flags.
 *
 * Parses @argv[1..] and appends @argv[0] to the internal diagnostic command
 * path. Remaining arguments are compacted into @argv starting at index zero and
 * terminated with %NULL.
 *
 * Return: Number of remaining arguments.
 */
int cli_parse(int argc, const char **argv, struct cli_entry *ents,
	      const char **usage, uint64_t flags);

/**
 * macro cli_for_each_option - Iterate over entries with a long option name.
 * @ent: Cursor pointing to a &struct cli_entry.
 * @head: Entry array terminated by CLI_END().
 *
 * Skips %CLI_ENTRY_GROUP, %CLI_ENTRY_CMD, and entries with a %NULL name.
 */
#define cli_for_each_option(ent, head)					\
	cli_for_each_entry_of(ent, head,				\
			      ~(CLI_ENTRY_GROUP | CLI_ENTRY_CMD))	\
		if (!(ent)->name)					\
			continue;					\
		else

/**
 * macro cli_for_each_flag - Iterate over entries with a short flag alias.
 * @ent: Cursor pointing to a &struct cli_entry.
 * @head: Entry array terminated by CLI_END().
 *
 * Skips entries with a zero alias.
 */
#define cli_for_each_flag(ent, head)	\
	cli_for_each_entry(ent, head)	\
		if (!(ent)->alias)	\
			continue;	\
		else

/**
 * macro cli_for_each_entry_of - Iterate over entries matching a type mask.
 * @ent: Cursor pointing to a &struct cli_entry.
 * @head: Entry array terminated by CLI_END().
 * @__type: Bitmask of &enum cli_entry_type values.
 */
#define cli_for_each_entry_of(ent, head, __type)	\
	cli_for_each_entry(ent, head)			\
		if (!((ent)->type & (__type)))		\
			continue;			\
		else

/**
 * macro cli_for_each_entry - Iterate over all entries before %CLI_ENTRY_END.
 * @ent: Cursor pointing to a &struct cli_entry.
 * @head: Entry array terminated by CLI_END().
 */
#define cli_for_each_entry(ent, head) \
	for (ent = head; (ent)->type != CLI_ENTRY_END; (ent)++)

#endif /* CLI_H */
