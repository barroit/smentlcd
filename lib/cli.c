// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "cli.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>

#include "bits.h"
#include "list.h"
#include "patch/strchrnul.h"
#include "print.h"
#include "strbuf.h"
#include "strlist.h"
#include "strtox.h"
#include "strutil.h"
#include "xalloc.h"

#define PARSE_HAS_CMD bits_at(0)
#define PARSE_GOT_CMD bits_at(1)
#define PARSE_STOP    bits_at(2)

#define OPT_FLAG  bits_at(0)
#define OPT_RESET bits_at(1)

#define USAGE_WRAP_MIN 48
#define USAGE_LINE_LEN 80

#define USAGE_SYNOPSIS_INDENT 2
#define USAGE_DESC_MARGIN     2

struct ctx {
	struct cli_entry *ents;
	const char **usage;
	uint64_t flags;

	uint64_t state;
	struct list_head modes;

	int argc;
	const char **argv;

	int outc;
	const char **outv;
};

struct mode {
	struct cli_entry *ent;
	uint64_t flags;

	struct list_head list;
};

static struct strbuf cli_path = SB_INIT();

static const char *token_peek(struct ctx *ctx)
{
	return ctx->argv[0];
}

static const char *token_consume(struct ctx *ctx)
{
	ctx->argc--;
	ctx->argv++;
	return ctx->argv[-1];
}

static void token_emit(struct ctx *ctx, const char *token)
{
	ctx->outv[ctx->outc] = token;
	ctx->outc++;
}

static char *format_entry_name(struct cli_entry *ent, uint64_t flags)
{
	struct strbuf sb = SB_INIT();

	if (flags & OPT_FLAG)
		sb_writef(&sb, "flag '-%c'", ent->alias);
	else
		sb_writef(&sb, "option '--%s%s'",
			  flags & OPT_RESET ? "no-" : "", ent->name);

	return sb.buf;
}

static void mode_record(struct list_head *modes, struct cli_entry *ent,
			uint64_t flags)
{
	struct mode *mode;
	char *__this;
	char *__other;

	list_foreach_entry(mode, modes, list) {
		if (ent == mode->ent)
			return;
		else if (ent->dst != mode->ent->dst)
			continue;

		__other = format_entry_name(ent, flags);
		__this = format_entry_name(mode->ent, mode->flags);
		die("%s and %s cannot be used together", __other, __this);
	}

	mode = xmalloc(sizeof(*mode));
	mode->ent = ent;
	mode->flags = flags;
	list_add(&mode->list, modes);
}

static void mode_free(struct list_head *head)
{
	struct mode *mode;
	struct mode *tmp;

	list_foreach_entry_safe(mode, tmp, head, list) {
		list_del(&mode->list);
		free(mode);
	}
}

static size_t term_get_cols_env(void)
{
	const char *env = getenv("COLUMNS");

	if (env && *env) {
		int err;
		size_t cols;

		err = strtox_size(env, 10, &cols);
		if (!err)
			return cols;
	}

	return 0;
}

static size_t term_get_cols_fd(FILE *stream)
{
	int ret;
	int fd = fileno(stream);
	struct winsize ws;

	ret = ioctl(fd, TIOCGWINSZ, &ws);
	if (ret != -1)
		return ws.ws_col;

	return 0;
}

static const char *cmd_name_skip(const char *str)
{
	while (isalnum(*str) || isspace(*str) ||
	       (*str == '-' && !isspace(str[-1])))
		str++;

	return str;
}

static const char *cmd_name_default(struct cli_entry *ents)
{
	struct cli_entry *ent;

	cli_for_each_entry_of(ent, ents, CLI_ENTRY_CMD) {
		if (!memcmp(ent->dst, &ent->data, sizeof(ent->data)))
			return ent->name;
	}

	cc_trap();
}

static void show_usage_cmd(FILE *stream, size_t cols, const char **usage)
{
	static struct strlist sl = SL_INIT(sl, SL_USE_SB);

	const char *tag = "usage: ";
	size_t tag_len = strlen("usage: ");

	while (*usage) {
		const char *line = *usage;
		const char *rest = cmd_name_skip(line);
		size_t cmd_len = rest - line;
		size_t pad = tag_len + cmd_len;
		char *str;

		fprintf(stream, "%*s%.*s", (int)tag_len, tag, (int)cmd_len,
			line);

		if (!*rest) {
			putc('\n', stream);
			goto next;
		}

		if (pad >= cols / 2) {
			pad = tag_len;
			fprintf(stream, "\n%*s", (int)pad, "");
		}

		sl_read_line(&sl, rest, cols - pad);
		str = sl_pop(&sl);

		fputs(str, stream);
		putc('\n', stream);

		while (str = sl_pop(&sl))
			fprintf(stream, "%*s%s\n", (int)pad, "", str);

next:
		usage++;
		tag = "or: ";
	}

	putc('\n', stream);
}

static void format_synopsis(struct strbuf *sb, const struct cli_entry *ent)
{
	const char *fmt;
	int has_hint_fmt;

	if (ent->type == CLI_ENTRY_CMD) {
		sb_write_str(sb, ent->name);
		return;
	}

	if (ent->alias)
		sb_writef(sb, ent->name ? "-%c, " : "-%c", ent->alias);

	if (ent->name) {
		fmt = ent->flags & CLI_OPT_NEGATABLE ? "--[no-]%s" : "--%s";
		sb_writef(sb, fmt, ent->name);
	}

	if (!ent->hint)
		return;

	has_hint_fmt = !!strpbrk(ent->hint, "()<>[]|");
	if (ent->flags & CLI_OPT_WEAK_ARG)
		if (ent->name)
			fmt = has_hint_fmt ? "[=%s]" : "[=<%s>]";
		else
			fmt = has_hint_fmt ? "[%s]" : "[<%s>]";
	else
		fmt = has_hint_fmt ? " %s" : " <%s>";

	sb_writef(sb, fmt, ent->hint);
}

static void show_usage_opt(FILE *stream, size_t cols,
			   const struct cli_entry *ents)
{
	static struct strlist sl = SL_INIT(sl, SL_USE_SB);
	static struct strbuf sb = SB_INIT();

	size_t align_max = cols / 2;
	size_t align_opt = 0;
	size_t align_cmd = 0;

	const struct cli_entry *ent;

	cli_for_each_entry_of(ent, ents, ~CLI_ENTRY_GROUP) {
		size_t len;
		size_t *align = ent->type == CLI_ENTRY_CMD ? &align_cmd :
							     &align_opt;

		if (sb.buf)
			sb_trunc(&sb, 0);

		format_synopsis(&sb, ent);
		len = USAGE_SYNOPSIS_INDENT + sb.len;

		if (len <= align_max && len > *align)
			*align = len;
	}

	cli_for_each_entry(ent, ents) {
		size_t len;
		size_t align = ent->type == CLI_ENTRY_CMD ? align_cmd :
							    align_opt;
		size_t pad = align + USAGE_DESC_MARGIN;
		char *str;

		if (ent->type == CLI_ENTRY_GROUP) {
			if (ent != ents)
				putc('\n', stream);

			if (*ent->name) {
				fputs(ent->name, stream);
				putc('\n', stream);
			}
			continue;
		}

		if (sb.buf)
			sb_trunc(&sb, 0);

		format_synopsis(&sb, ent);
		len = USAGE_SYNOPSIS_INDENT + sb.len;

		fprintf(stream, "%*s%s", USAGE_SYNOPSIS_INDENT, "", sb.buf);

		if (len > align) {
			putc('\n', stream);
			len = 0;
		}

		sl_read_line(&sl, ent->help, cols - pad);
		str = sl_pop(&sl);

		fprintf(stream, "%*s%s\n", (int)(pad - len), "", str);

		while (str = sl_pop(&sl))
			fprintf(stream, "%*s%s\n", (int)pad, "", str);
	}

	if (ents->type != CLI_ENTRY_END)
		putc('\n', stream);
}

static void show_usage(struct ctx *ctx, FILE *stream)
{
	size_t cols = term_get_cols_env();

	if (!cols)
		cols = term_get_cols_fd(stream);

	if (cols < USAGE_WRAP_MIN)
		cols = SIZE_MAX;
	else if (cols > USAGE_LINE_LEN)
		cols = USAGE_LINE_LEN;

	show_usage_cmd(stream, cols, ctx->usage);
	show_usage_opt(stream, cols, ctx->ents);
}

static void parse_end_of_options(struct ctx *ctx)
{
	if (ctx->state & PARSE_HAS_CMD && !(ctx->flags & CLI_WEAK_CMD)) {
		pr_err("'%s' requires a command", cli_path.buf);
		show_usage(ctx, stderr);
		exit(EXIT_FAILURE);
	}

	if (!(ctx->flags & CLI_WEAK_CMD))
		token_consume(ctx);

	ctx->state |= PARSE_STOP;
}

static void parse_operand(struct ctx *ctx, const char *token)
{
	if (ctx->flags & CLI_STOP_OPERAND) {
		ctx->state |= PARSE_STOP;
	} else if (ctx->state & PARSE_HAS_CMD) {
		struct cli_entry *ent;

		cli_for_each_entry_of(ent, ctx->ents, CLI_ENTRY_CMD) {
			if (strcmp(ent->name, token))
				continue;

			memcpy(ent->dst, &ent->data, sizeof(ent->data));
			ctx->state |= PARSE_GOT_CMD | PARSE_STOP;
			return;
		}

		if (ctx->flags & CLI_WEAK_CMD)
			ctx->state |= PARSE_STOP;
		else
			die("unknown command '%s'", token);
	} else {
		token_consume(ctx);
		token_emit(ctx, token);
	}
}

static void set_flag(struct cli_entry *ent, const char *arg, uint64_t flags)
{
	uint64_t *dst = ent->dst;
	uint64_t mask = (uint64_t)ent->data;

	if (flags & OPT_RESET)
		*dst &= ~mask;
	else
		*dst |= mask;
}

static void set_count(struct cli_entry *ent, const char *arg, uint64_t flags)
{
	int *dst = ent->dst;

	if (flags & OPT_RESET)
		*dst = 0;
	else
		*dst += 1;
}

static void set_number(struct cli_entry *ent, const char *arg, uint64_t flags)
{
	int err;
	uint64_t *dst = ent->dst;
	const char *str = arg ?: ent->data;
	char *__name;

	if (flags & OPT_RESET) {
		*dst = 0;
		return;
	}

	if (ent->flags & CLI_OPT_SIGNED)
		err = strtox_s64(str, 0, (int64_t *)dst);
	else
		err = strtox_u64(str, 0, dst);

	if (err) {
		__name = format_entry_name(ent, flags);
		die_errno("failed to parse integer '%s' for %s", str, __name);
	}
}

static void set_string(struct cli_entry *ent, const char *arg,
			  uint64_t flags)
{
	const char **dst = ent->dst;

	if (flags & OPT_RESET)
		*dst = NULL;
	else
		*dst = arg ?: ent->data;
}

static void set_mode(struct cli_entry *ent, const char *arg, uint64_t flags)
{
	int *dst = ent->dst;

	*dst = (int)(intptr_t)ent->data;
}

static void set_choice(struct cli_entry *ent, const char *arg, uint64_t flags)
{
	const char **dst = ent->dst;
	const char **choices = (const char **)ent->data;
	struct strbuf sb = SB_INIT();
	char *__name;

	if (flags & OPT_RESET) {
		*dst = NULL;
		return;
	}

	if (!arg) {
		*dst = *choices;
		return;
	}

	*dst = arg;
	while (*choices)
		if (!strcmp(*dst, *choices++))
			return;

	choices = (const char **)ent->data;
	while (*choices)
		sb_writef(&sb, "  %s\n", *choices++);
	sb_chop(&sb, 1);

	__name = format_entry_name(ent, flags);
	die("invalid value '%s' for %s, valid choices are:\n%s", *dst, __name,
	    sb.buf);
}

static void apply_entry(struct ctx *ctx, struct cli_entry *ent, const char *arg,
			uint64_t flags)
{
	static typeof(set_flag) *fns[] = {
		[bits_idxof(CLI_ENTRY_FLAG)]   = set_flag,
		[bits_idxof(CLI_ENTRY_COUNT)]  = set_count,
		[bits_idxof(CLI_ENTRY_NUMBER)] = set_number,
		[bits_idxof(CLI_ENTRY_STRING)] = set_string,
		[bits_idxof(CLI_ENTRY_MODE)]   = set_mode,
		[bits_idxof(CLI_ENTRY_CHOICE)] = set_choice,
	};

	if (ent->type == CLI_ENTRY_HELP) {
		show_usage(ctx, stdout);
		exit(EXIT_SUCCESS);
	}

	fns[bits_idxof(ent->type)](ent, arg, flags);

	if (ent->type == CLI_ENTRY_MODE)
		mode_record(&ctx->modes, ent, flags);
}

static void parse_option(struct ctx *ctx, const char *token)
{
	const char *name = &token[2];
	const char *sep = strchrnul(name, '=');
	int reset = !str_skip2(name, "no-", &name);
	size_t len = sep - name;
	int abbrev = !(ctx->flags & (CLI_WEAK_CMD | CLI_KEEP_UNKNOWN));

	const char *__name = &token[2];
	size_t __len = sep - __name;

	struct cli_entry *ent;
	struct cli_entry *this = NULL;
	struct cli_entry *other = NULL;

	const char *arg = *sep ? &sep[1] : NULL;
	uint64_t flags;

	if (!len)
		die("invalid option '--%s'", __name);

	cli_for_each_option(ent, ctx->ents) {
		size_t ent_len = strlen(ent->name);
		int ent_negatable = !!(ent->flags & CLI_OPT_NEGATABLE);

		if (len == ent_len && !strncmp(name, ent->name, len)) {
			if (reset && !ent_negatable)
				die("option '--%.*s' isn't available",
				    (int)__len, __name);
			this = ent;
			other = NULL;
			break;
		}

		if (abbrev && len < ent_len && !(reset && !ent_negatable) &&
		    !strncmp(name, ent->name, len)) {
			if (this)
				other = this;
			this = ent;
		}
	}

	if (other)
		die("ambiguous option '--%.*s', could be '--%s%s' or '--%s%s'",
		    (int)__len, __name,
		    reset ? "no-" : "", other->name,
		    reset ? "no-" : "", this->name);

	if (!this) {
		if (ctx->flags & CLI_WEAK_CMD) {
			ctx->state |= PARSE_STOP;
		} else if (ctx->flags & CLI_KEEP_UNKNOWN) {
			token = token_consume(ctx);
			token_emit(ctx, token);
		} else {
			die("unknown option '--%.*s'", (int)__len, __name);
		}
		return;
	}

	token_consume(ctx);
	flags = reset ? OPT_RESET : 0;

	if (flags & OPT_RESET || this->flags & CLI_OPT_NO_ARG) {
		if (arg)
			die("option '--%s%s' takes no value",
			    flags & OPT_RESET ? "no-" : "", this->name);
	} else if (!arg && !(this->flags & CLI_OPT_WEAK_ARG)) {
		if (!ctx->argc)
			die("option '--%s' requires a value", this->name);
		arg = token_consume(ctx);
	}

	apply_entry(ctx, this, arg, flags);
}

static const char *format_flag(const char *tail)
{
	static struct strlist ref = SL_INIT(ref, SL_USE_REF);

	struct strbuf sb = SB_INIT();

	sb_writef(&sb, "-%s", tail);

#ifdef CONFIG_IGNORE_ANNOTATED_LEAKS
	sl_push(&ref, sb.buf);
#endif
	return sb.buf;
}

static void parse_flag(struct ctx *ctx, const char *token)
{
	const char *str = &token[1];
	const char *rest;

	while (*str) {
		struct cli_entry *ent;

		cli_for_each_flag(ent, ctx->ents)
			if (ent->alias == *str)
				break;

		if (ent->type == CLI_ENTRY_END) {
			if (ctx->flags & CLI_WEAK_CMD) {
				ctx->state |= PARSE_STOP;

				if (str != &token[1])
					goto emit_unknown;

				return;
			} else if (ctx->flags & CLI_KEEP_UNKNOWN) {
				if (str != &token[1])
					goto emit_unknown;

				token_consume(ctx);
				token_emit(ctx, token);
				return;
			}

			die("unknown flag '-%c'", *str);
		}

		if (!(ent->flags & CLI_OPT_NO_ARG)) {
			const char *arg = str[1] ? &str[1] : NULL;

			token_consume(ctx);
			if (!arg && !(ent->flags & CLI_OPT_WEAK_ARG)) {
				if (!ctx->argc)
					die("flag '-%c' requires a value",
					    ent->alias);
				arg = token_consume(ctx);
			}

			apply_entry(ctx, ent, arg, OPT_FLAG);
			return;
		}

		apply_entry(ctx, ent, NULL, OPT_FLAG);
		str++;
	}

	token_consume(ctx);
	return;

emit_unknown:
	rest = format_flag(str);
	token_consume(ctx);
	token_emit(ctx, rest);
}

static void parse_item(struct ctx *ctx)
{
	const char *token = token_peek(ctx);

	if (!strcmp(token, "--")) {
		parse_end_of_options(ctx);
	} else if (token[0] != '-' || !strcmp(token, "-")) {
		parse_operand(ctx, token);
	} else if (token[0] == '-' && token[1] == '-') {
		parse_option(ctx, token);
	} else if (token[0] == '-') {
		parse_flag(ctx, token);
	}
}

static void validate_setup(const struct ctx *ctx)
{
	const struct cli_entry *ent;

	cli_for_each_entry(ent, ctx->ents) {
		switch (ent->type) {
		case CLI_ENTRY_NUMBER:
			BUG_ON(ent->flags & CLI_OPT_WEAK_ARG && !ent->data);
		}
	}

	BUG_ON(ctx->state & PARSE_HAS_CMD &&
	       ctx->flags & (CLI_NO_OPERAND | CLI_STOP_OPERAND));

	BUG_ON(ctx->state & PARSE_HAS_CMD && !(ctx->flags & CLI_WEAK_CMD) &&
	       ctx->flags & CLI_KEEP_UNKNOWN);

	BUG_ON(bits_has_all(ctx->flags, CLI_KEEP_UNKNOWN | CLI_NO_OPERAND));

	BUG_ON(bits_has_all(ctx->flags, CLI_KEEP_UNKNOWN | CLI_STOP_OPERAND));
}

int cli_parse(int argc, const char **argv, struct cli_entry *ents,
	      const char **usage, uint64_t flags)
{
	struct cli_entry *ent;
	int total;
	struct ctx ctx = {
		.ents  = ents,
		.usage = usage,
		.flags = flags,

		.state = 0,
		.modes = LIST_HEAD_INIT(ctx.modes),

		.argc  = argc - 1,
		.argv  = &argv[1],

		.outc  = (flags & CLI_WEAK_CMD) ? 1 : 0,
		.outv  = argv,
	};

	if (cli_path.len)
		sb_write_ch(&cli_path, ' ');
	sb_write_str(&cli_path, argv[0]);

	cli_for_each_entry_of(ent, ents, CLI_ENTRY_CMD) {
		ctx.state |= PARSE_HAS_CMD;
		break;
	}

	validate_setup(&ctx);

	while (!(ctx.state & PARSE_STOP) && ctx.argc > 0)
		parse_item(&ctx);

	mode_free(&ctx.modes);

	if (ctx.state & PARSE_HAS_CMD && !(ctx.flags & CLI_WEAK_CMD) &&
	    !(ctx.state & PARSE_GOT_CMD)) {
		if (argc > 1)
			pr_err("'%s' requires a command", cli_path.buf);

		show_usage(&ctx, argc > 1 ? stderr : stdout);
		exit(argc > 1 ? EXIT_FAILURE : EXIT_SUCCESS);
	}

	if (ctx.flags & CLI_WEAK_CMD) {
		if (ctx.state & PARSE_GOT_CMD)
			ctx.outc = 0;
		else
			ctx.outv[0] = cmd_name_default(ents);
	}

	if (ctx.argc)
		memmove(&ctx.outv[ctx.outc], ctx.argv,
			ctx.argc * sizeof(*ctx.argv));
	total = ctx.outc + ctx.argc;

	if (ctx.flags & CLI_NO_OPERAND && total > 0)
		die("'%s' takes no arguments, got '%s'", cli_path.buf,
		    ctx.outv[0]);

	ctx.outv[total] = NULL;
	return total;
}
