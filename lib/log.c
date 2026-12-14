// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "log.h"

#include <assert.h>
#include <inttypes.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#include "ansi.h"
#include "cpp.h"
#include "log_nb.h"
#include "rio.h"
#include "strbuf.h"

#define PREFIX_BUF_LEN  0x200
#define MESSAGE_BUF_LEN 0x800

log_vwritef_fn log_vwritef = __log_vwritef;
log_nb_terminate_fn log_nb_terminate;
int log_nb_enabled = 0;

size_t __log_format_line(char *buf, size_t cap, const char *prefix,
			 const char *hint, const char *fmt, va_list ap)
{
	struct strbuf sb = SB_INIT_PREALLOC(buf, cap - 1);

	if (prefix) {
		sb_write_str(&sb, prefix);
		sb_write_ch(&sb, ' ');
	}

	sb_vwritef(&sb, fmt, ap);

	if (hint) {
		sb_write_str(&sb, "; ");
		sb_write_str(&sb, hint);
	}

	sb.buf[sb.len++] = '\n';
	return sb.len;
}

void __log_vwritef(int fd, const char *prefix, const char *hint,
		   const char *fmt, va_list ap)
{
	char buf[MESSAGE_BUF_LEN];
	size_t len = __log_format_line(buf, sizeof(buf), prefix, hint, fmt, ap);

	rwrite(fd, buf, len);
}

void log_writef(int fd, const char *prefix, const char *hint,
		const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	log_vwritef(fd, prefix, hint, fmt, ap);

	va_end(ap);
}

void log_vprintf(FILE *stream, const char *prefix, const char *hint,
		 const char *fmt, va_list ap)
{
	char buf[MESSAGE_BUF_LEN];
	size_t len = __log_format_line(buf, sizeof(buf), prefix, hint, fmt, ap);

	fwrite(buf, sizeof(*buf), len, stream);
}

void log_printf(FILE *stream, const char *prefix, const char *hint,
		const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	log_vprintf(stream, prefix, hint, fmt, ap);

	va_end(ap);
}

void __log_record(const char *func, const char *fmt, ...)
{
	int err;
	int nw = 0;
	va_list ap;
	char prefix[PREFIX_BUF_LEN];
	struct timespec tp;

	err = clock_gettime(CLOCK_MONOTONIC, &tp);
	assert(!err);

	if (IS_ENABLED(CONFIG_LOG_TIME)) {
		nw = snprintf(prefix, sizeof(prefix),
			      H("[%" PRIu64 ".%" PRIu64 "] ",
				ANSI_BOLD, ANSI_GREEN),
			      (uint64_t)tp.tv_sec, (uint64_t)tp.tv_nsec / 1000);
		assert(nw > 0);
	}

	nw = snprintf(&prefix[nw], sizeof(prefix) - nw, H("%s():", ANSI_WHITE),
		      func);
	assert(nw > 0);

	va_start(ap, fmt);
	log_vwritef(STDOUT_FILENO, prefix, NULL, fmt, ap);

	va_end(ap);
}

void __log_warn(const char *hint, const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	log_vwritef(STDERR_FILENO,
		    H("warn:", ANSI_BOLD, ANSI_YELLOW), hint, fmt, ap);

	va_end(ap);
}

void __log_error(const char *hint, const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	log_vwritef(STDERR_FILENO,
		    H("error:", ANSI_BOLD, ANSI_RED), hint, fmt, ap);

	va_end(ap);
}

void __log_die(const char *hint, const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	log_vwritef(STDERR_FILENO,
		    H("fatal:", ANSI_BOLD, ANSI_RED), hint, fmt, ap);

	if (log_nb_enabled)
		log_nb_terminate();

	exit(128);
}

void __log_bug(const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	log_vwritef(STDERR_FILENO, NULL, NULL, fmt, ap);

	abort();
}
