// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "strbuf.h"

#include "assert.h"
#include "test.h"

#define BUF_SIZE 512

TEST_DEFINE_POINT(sb_write_ch_append)
{
	char buf[BUF_SIZE] = { [4] = 'x' };
	struct strbuf sb = SB_INIT_PREALLOC(buf, sizeof(buf));
	size_t nr;

	tap->description = "sb_write_ch appends a character";

	nr = sb_write_str(&sb, "mik");
	ASSERT_EQ(nr, 3);

	nr = sb_write_ch(&sb, 'u');
	ASSERT_EQ(nr, 1);
	ASSERT_EQ(sb.len, 4);
	ASSERT_MEMEQ(sb.buf, "miku", sizeof("miku"));
	return 0;
}

TEST_DEFINE_POINT(sb_write_ch_at_mid)
{
	char buf[BUF_SIZE];
	struct strbuf sb = SB_INIT_PREALLOC(buf, sizeof(buf));
	size_t nr;

	tap->description = "sb_write_ch_at overwrites and truncates the rest";

	nr = sb_write_str(&sb, "miku");
	ASSERT_EQ(nr, 4);

	nr = sb_write_ch_at(&sb, 1, 'e');
	ASSERT_EQ(nr, 1);
	ASSERT_EQ(sb.len, 2);
	ASSERT_EQ(sb.buf[2], 0);
	ASSERT_STREQ(sb.buf, "me");
	return 0;
}

TEST_DEFINE_POINT(sb_write_ch_append_overflow)
{
	char buf[3];
	struct strbuf sb = SB_INIT_PREALLOC(buf, sizeof(buf));
	size_t nr;

	tap->description = "sb_write_ch rejects overflow on append";

	nr = sb_write_str(&sb, "39");
	ASSERT_EQ(nr, 2);

	nr = sb_write_ch(&sb, 'x');
	ASSERT_EQ(nr, 0);
	ASSERT_EQ(sb.len, 2);
	ASSERT_EQ(sb.cap, sizeof(buf));
	ASSERT_PTR_EQ(sb.buf, buf);
	ASSERT_MEMEQ(sb.buf, "39", sizeof(buf));
	return 0;
}

TEST_DEFINE_POINT(sb_write_str_empty)
{
	char buf[BUF_SIZE];
	struct strbuf sb = SB_INIT_PREALLOC(buf, sizeof(buf));
	size_t nr;

	tap->description = "sb_write_str handles an empty string";

	nr = sb_write_str(&sb, "");
	ASSERT_EQ(sb.len, 0);
	ASSERT_EQ(sb.buf[0], 0);
	ASSERT_EQ(nr, 0);

	ASSERT_STREQ(sb.buf, "");
	return 0;
}

TEST_DEFINE_POINT(sb_write_str_at_head)
{
	char buf[BUF_SIZE];
	struct strbuf sb = SB_INIT_PREALLOC(buf, sizeof(buf));
	size_t nr;

	tap->description = "sb_write_str_at replaces the string at offset zero";

	nr = sb_write_str(&sb, "miku");
	ASSERT_EQ(sb.len, 4);
	ASSERT_EQ(sb.buf[4], 0);
	ASSERT_EQ(nr, 4);

	nr = sb_write_str_at(&sb, 0, "39");
	ASSERT_EQ(sb.len, 2);
	ASSERT_EQ(sb.buf[2], 0);
	ASSERT_EQ(nr, 2);

	ASSERT_STREQ(sb.buf, "39");
	return 0;
}

TEST_DEFINE_POINT(sb_write_str_at_mid)
{
	char buf[BUF_SIZE];
	struct strbuf sb = SB_INIT_PREALLOC(buf, sizeof(buf));
	size_t nr;

	tap->description = "sb_write_str_at overwrites from the middle";

	nr = sb_write_str(&sb, "HatsuneMiku");
	ASSERT_EQ(sb.len, 11);
	ASSERT_EQ(sb.buf[11], 0);
	ASSERT_EQ(nr, 11);

	nr = sb_write_str_at(&sb, 7, " Miku");
	ASSERT_EQ(sb.len, 12);
	ASSERT_EQ(sb.buf[12], 0);
	ASSERT_EQ(nr, 5);

	ASSERT_STREQ(sb.buf, "Hatsune Miku");
	return 0;
}

TEST_DEFINE_POINT(sb_write_str_at_tail)
{
	char buf[BUF_SIZE];
	struct strbuf sb = SB_INIT_PREALLOC(buf, sizeof(buf));
	size_t nr;

	tap->description = "sb_write_str_at appends at the current length";

	nr = sb_write_str(&sb, "mi");
	ASSERT_EQ(sb.len, 2);
	ASSERT_EQ(sb.buf[2], 0);
	ASSERT_EQ(nr, 2);

	nr = sb_write_str_at(&sb, sb.len, "ku");
	ASSERT_EQ(sb.len, 4);
	ASSERT_EQ(sb.buf[4], 0);
	ASSERT_EQ(nr, 2);

	ASSERT_STREQ(sb.buf, "miku");
	return 0;
}

TEST_DEFINE_POINT(sb_write_str_exact_fit)
{
	char buf[3] = { [2] = 'x' };
	struct strbuf sb = SB_INIT_PREALLOC(buf, sizeof(buf));
	size_t nr;

	tap->description = "sb_write_str writes a string that fills the buffer";

	nr = sb_write_str(&sb, "39");
	ASSERT_EQ(nr, 2);
	ASSERT_EQ(sb.len, 2);
	ASSERT_MEMEQ(sb.buf, "39", sizeof(buf));
	return 0;
}

TEST_DEFINE_POINT(sb_write_str_empty_overflow)
{
	char buf[2] = { 0, 'x' };
	struct strbuf sb = SB_INIT_PREALLOC(buf, sizeof(buf));
	size_t nr;

	tap->description = "sb_write_str rejects overflow on an empty buffer";

	nr = sb_write_str(&sb, "39");
	ASSERT_EQ(nr, 0);
	ASSERT_EQ(sb.len, 0);
	ASSERT_EQ(sb.cap, sizeof(buf));
	ASSERT_PTR_EQ(sb.buf, buf);
	ASSERT_MEMEQ(sb.buf, "\0x", sizeof(buf));
	return 0;
}

TEST_DEFINE_POINT(sb_write_str_append_overflow)
{
	char buf[4] = { [3] = 'x' };
	struct strbuf sb = SB_INIT_PREALLOC(buf, sizeof(buf));
	size_t nr;

	tap->description = "sb_write_str rejects overflow on append";

	nr = sb_write_str(&sb, "39");
	ASSERT_EQ(nr, 2);

	nr = sb_write_str(&sb, "42");
	ASSERT_EQ(nr, 0);
	ASSERT_EQ(sb.len, 2);
	ASSERT_EQ(sb.cap, sizeof(buf));
	ASSERT_PTR_EQ(sb.buf, buf);
	ASSERT_MEMEQ(sb.buf, "39\0x", sizeof(buf));
	return 0;
}

TEST_DEFINE_POINT(sb_writef_empty)
{
	char buf[BUF_SIZE];
	struct strbuf sb = SB_INIT_PREALLOC(buf, sizeof(buf));
	size_t nr;

	tap->description = "sb_writef handles empty output";

	nr = sb_writef(&sb, "%s", "");
	ASSERT_EQ(sb.len, 0);
	ASSERT_EQ(sb.buf[0], 0);
	ASSERT_EQ(nr, 0);

	ASSERT_STREQ(sb.buf, "");
	return 0;
}

TEST_DEFINE_POINT(sb_writef_at_head)
{
	char buf[BUF_SIZE];
	struct strbuf sb = SB_INIT_PREALLOC(buf, sizeof(buf));
	size_t nr;

	tap->description = "sb_writef_at replaces the string at offset zero";

	nr = sb_writef_at(&sb, 0, "%s", "miku");
	ASSERT_EQ(sb.len, 4);
	ASSERT_EQ(sb.buf[4], 0);
	ASSERT_EQ(nr, 4);

	nr = sb_writef_at(&sb, 0, "%d", 39);
	ASSERT_EQ(sb.len, 2);
	ASSERT_EQ(sb.buf[2], 0);
	ASSERT_EQ(nr, 2);

	ASSERT_STREQ(sb.buf, "39");
	return 0;
}

TEST_DEFINE_POINT(sb_writef_at_mid)
{
	char buf[BUF_SIZE];
	struct strbuf sb = SB_INIT_PREALLOC(buf, sizeof(buf));
	size_t nr;

	tap->description = "sb_writef_at overwrites from the middle";

	nr = sb_writef_at(&sb, 0, "%s%s", "Hatsune", "Miku");
	ASSERT_EQ(sb.len, 11);
	ASSERT_EQ(sb.buf[11], 0);
	ASSERT_EQ(nr, 11);

	nr = sb_writef_at(&sb, 7, " %s", "Miku");
	ASSERT_EQ(sb.len, 12);
	ASSERT_EQ(sb.buf[12], 0);
	ASSERT_EQ(nr, 5);

	ASSERT_STREQ(sb.buf, "Hatsune Miku");
	return 0;
}

TEST_DEFINE_POINT(sb_writef_tail)
{
	char buf[BUF_SIZE];
	struct strbuf sb = SB_INIT_PREALLOC(buf, sizeof(buf));
	size_t nr;

	tap->description = "sb_writef appends formatted output";

	nr = sb_writef_at(&sb, 0, "%s", "mi");
	ASSERT_EQ(sb.len, 2);
	ASSERT_EQ(sb.buf[2], 0);
	ASSERT_EQ(nr, 2);

	nr = sb_writef(&sb, "%s", "ku");
	ASSERT_EQ(sb.len, 4);
	ASSERT_EQ(sb.buf[4], 0);
	ASSERT_EQ(nr, 2);

	ASSERT_STREQ(sb.buf, "miku");
	return 0;
}

TEST_DEFINE_POINT(sb_writef_exact_fit)
{
	char buf[3] = { [2] = 'x' };
	struct strbuf sb = SB_INIT_PREALLOC(buf, sizeof(buf));
	size_t nr;

	tap->description = "sb_writef writes output that fills the buffer";

	nr = sb_writef(&sb, "%d", 39);
	ASSERT_EQ(nr, 2);
	ASSERT_EQ(sb.len, 2);
	ASSERT_MEMEQ(sb.buf, "39", sizeof(buf));
	return 0;
}

TEST_DEFINE_POINT(sb_writef_at_empty_overflow)
{
	char buf[2] = { 0, 'x' };
	struct strbuf sb = SB_INIT_PREALLOC(buf, sizeof(buf));
	size_t nr;

	tap->description = "sb_writef_at rejects overflow on an empty buffer";

	nr = sb_writef_at(&sb, 0, "%d", 39);
	ASSERT_EQ(nr, 0);
	ASSERT_EQ(sb.len, 0);
	ASSERT_EQ(sb.cap, sizeof(buf));
	ASSERT_PTR_EQ(sb.buf, buf);
	ASSERT_MEMEQ(sb.buf, "\0x", sizeof(buf));
	return 0;
}

TEST_DEFINE_POINT(sb_writef_at_append_overflow)
{
	char buf[4] = { [3] = 'x' };
	struct strbuf sb = SB_INIT_PREALLOC(buf, sizeof(buf));
	size_t nr;

	tap->description = "sb_writef_at rejects overflow on append";

	nr = sb_writef_at(&sb, 0, "%d", 39);
	ASSERT_EQ(nr, 2);

	nr = sb_writef_at(&sb, sb.len, "%d", 42);
	ASSERT_EQ(nr, 0);
	ASSERT_EQ(sb.len, 2);
	ASSERT_EQ(sb.cap, sizeof(buf));
	ASSERT_PTR_EQ(sb.buf, buf);
	ASSERT_MEMEQ(sb.buf, "39\0x", sizeof(buf));
	return 0;
}
