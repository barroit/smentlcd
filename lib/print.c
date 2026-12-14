// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "print.h"

#include <assert.h>
#include <inttypes.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#include "ansi.h"
#include "rio.h"
#include "strbuf.h"

#define PREFIX_BUF_SIZE 0x200

typedef char pr_buf_t[CONFIG_PR_BUF_SIZE];

static void sync_write(int fd, const void *buf, size_t len)
{
	rwrite(fd, buf, len);
}

static void (*write_fn)(int fd, const void *buf, size_t len) = sync_write;
static void (*flush_fn)(void);

void pr_set_sink(void (*__write_fn)(int fd, const void *buf, size_t len),
		 void (*__flush_fn)(void))
{
	write_fn = __write_fn ?: sync_write;
	flush_fn = __flush_fn;
}

static size_t format_line(pr_buf_t buf, const char *prefix,
			  const char *hint, const char *fmt, va_list ap)
{
	struct strbuf sb = SB_INIT_PREALLOC(buf, sizeof(pr_buf_t));

	if (prefix) {
		sb_write_str(&sb, prefix);
		sb_write_ch(&sb, ' ');
	}

	sb_vwritef(&sb, fmt, ap);

	if (hint) {
		sb_write_str(&sb, "; ");
		sb_write_str(&sb, hint);
	}

	buf[sb.len++] = '\n';
	return sb.len;
}

void __pr_debug(const char *func, const char *fmt, ...)
{
	char prefix[PREFIX_BUF_SIZE] = "";
	struct strbuf sb = SB_INIT_PREALLOC(prefix, sizeof(prefix));

	pr_buf_t buf;
	va_list ap;
	size_t len;

	if (IS_ENABLED(CONFIG_PR_TIME)) {
		struct timespec tp;
		int err = clock_gettime(CLOCK_MONOTONIC, &tp);

		assert(!err);
		sb_writef(&sb, H("[%" PRIu64 ".%06" PRIu64 "] ",
				 ANSI_BOLD, ANSI_GREEN),
			  (uint64_t)tp.tv_sec, (uint64_t)tp.tv_nsec / 1000);
	}

	sb_writef(&sb, H("%s():", ANSI_WHITE), func);

	va_start(ap, fmt);
	len = format_line(buf, prefix, NULL, fmt, ap);
	va_end(ap);

	write_fn(STDOUT_FILENO, buf, len);
}

void __pr_info(const char *fmt, ...)
{
	pr_buf_t buf;
	va_list ap;
	size_t len;

	va_start(ap, fmt);
	len = format_line(buf, H("info:", ANSI_BOLD, ANSI_CYAN), NULL, fmt, ap);
	va_end(ap);

	write_fn(STDOUT_FILENO, buf, len);
}

void __pr_warn(const char *hint, const char *fmt, ...)
{
	pr_buf_t buf;
	va_list ap;
	size_t len;

	va_start(ap, fmt);
	len = format_line(buf, H("warn:", ANSI_BOLD, ANSI_YELLOW), hint, fmt,
			  ap);
	va_end(ap);

	write_fn(STDERR_FILENO, buf, len);
}

void __pr_err(const char *hint, const char *fmt, ...)
{
	pr_buf_t buf;
	va_list ap;
	size_t len;

	va_start(ap, fmt);
	len = format_line(buf, H("error:", ANSI_BOLD, ANSI_RED), hint, fmt, ap);
	va_end(ap);

	write_fn(STDERR_FILENO, buf, len);
}

void __pr_die(const char *hint, const char *fmt, ...)
{
	pr_buf_t buf;
	va_list ap;
	size_t len;

	va_start(ap, fmt);
	len = format_line(buf, H("fatal:", ANSI_BOLD, ANSI_RED), hint, fmt, ap);
	va_end(ap);

	if (flush_fn)
		flush_fn();

	sync_write(STDERR_FILENO, buf, len);
	exit(128);
}

void __pr_bug(const char *fmt, ...)
{
	pr_buf_t buf;
	va_list ap;
	size_t len;

	va_start(ap, fmt);
	len = format_line(buf, NULL, NULL, fmt, ap);
	va_end(ap);

	sync_write(STDERR_FILENO, buf, len);
	abort();
}
