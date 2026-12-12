// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "log.h"
#include "rio.h"
#include "uniassert.h"
#include "unitest.h"

unitest_begin();

static int assert_stream_eq(FILE *stream, const char *expect)
{
	int fd = fileno(stream);
	char buf[4096];
	ssize_t nr;
	size_t len = strlen(expect);

	uniassert_equal_signed(lseek(fd, 0, SEEK_SET), 0);

	nr = rread(fd, buf, sizeof(buf) - 1);
	uniassert_equal_signed(nr, len);

	buf[nr] = 0;
	uniassert_strequal(buf, expect);

	return 0;
}

unitest_routine(logf_fd_empty)
{
	FILE *stream = tmpfile();
	int fd;

	uniassert_is(stream);
	fd = fileno(stream);

	log_writef(fd, NULL, NULL, "%s", "");
	return assert_stream_eq(stream, "\n");
}

unitest_routine(logf_fd_fmt)
{
	FILE *stream = tmpfile();
	int fd;

	uniassert_is(stream);
	fd = fileno(stream);

	log_writef(fd, NULL, NULL, "Hatsune %s", "Miku");
	return assert_stream_eq(stream, "Hatsune Miku\n");
}

unitest_routine(logf_fd_prefix)
{
	FILE *stream = tmpfile();
	int fd;

	uniassert_is(stream);
	fd = fileno(stream);

	log_writef(fd, "error:", NULL, "Hatsune %s", "Miku");
	return assert_stream_eq(stream, "error: Hatsune Miku\n");
}

unitest_routine(logf_fd_hint)
{
	FILE *stream = tmpfile();
	int fd;

	uniassert_is(stream);
	fd = fileno(stream);

	log_writef(fd, NULL, "try again", "Hatsune %s", "Miku");
	return assert_stream_eq(stream, "Hatsune Miku; try again\n");
}

unitest_routine(logf_fd_prefix_hint)
{
	FILE *stream = tmpfile();
	int fd;

	uniassert_is(stream);
	fd = fileno(stream);

	log_writef(fd, "fatal:", "try again", "Hatsune %s", "Miku");
	return assert_stream_eq(stream, "fatal: Hatsune Miku; try again\n");
}

unitest_routine(logf_fd_overflow)
{
	FILE *stream = tmpfile();
	int fd;
	char expect[2048];
	char fill[2048];
	char msg[2048];

	uniassert_is(stream);
	fd = fileno(stream);

	memset(fill, '3', sizeof(fill));
	fill[sizeof(fill) - 1] = 0;

	memset(msg, 'm', sizeof(msg));
	msg[sizeof(msg) - 2] = 0;

	memset(expect, 'm', sizeof(expect));
	expect[sizeof(expect) - 2] = '\n';
	expect[sizeof(expect) - 1] = 0;

	log_writef(fd, NULL, fill, "%s", msg);
	return assert_stream_eq(stream, expect);
}

unitest_routine(logf_fd_prefix_overflow)
{
	FILE *stream = tmpfile();
	int fd;
	char expect[2048];
	char fill[2048];
	char msg[2048];

	uniassert_is(stream);
	fd = fileno(stream);

	memset(fill, '3', sizeof(fill));
	fill[sizeof(fill) - 1] = 0;

	memset(msg, 'm', sizeof(msg));
	msg[sizeof(msg) - 4] = 0;

	memset(expect, 'm', sizeof(expect));
	expect[0] = 'x';
	expect[1] = ' ';
	expect[sizeof(expect) - 2] = '\n';
	expect[sizeof(expect) - 1] = 0;

	log_writef(fd, "x", fill, "%s", msg);
	return assert_stream_eq(stream, expect);
}

unitest_end();
