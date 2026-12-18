// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "strbuf.h"

#include "assert.h"
#include "test.h"

#define BUF_SIZE 512

TEST_DEFINE_POINT(sb_chop_tail)
{
	char buf[BUF_SIZE];
	struct strbuf sb = SB_INIT_PREALLOC(buf, sizeof(buf));

	tap->description = "sb_chop removes trailing bytes";

	sb_write_str(&sb, "Hatsune Miku");
	sb_chop(&sb, 5);

	ASSERT_EQ(sb.len, 7);
	ASSERT_EQ(sb.buf[7], 0);
	ASSERT_STREQ(sb.buf, "Hatsune");
	return 0;
}

TEST_DEFINE_POINT(sb_chop_zero)
{
	char buf[BUF_SIZE];
	struct strbuf sb = SB_INIT_PREALLOC(buf, sizeof(buf));

	tap->description = "sb_chop leaves the buffer unchanged for zero bytes";

	sb_write_str(&sb, "miku");
	sb_chop(&sb, 0);

	ASSERT_EQ(sb.len, 4);
	ASSERT_EQ(sb.buf[4], 0);
	ASSERT_STREQ(sb.buf, "miku");
	return 0;
}

TEST_DEFINE_POINT(sb_chop_all)
{
	char buf[BUF_SIZE];
	struct strbuf sb = SB_INIT_PREALLOC(buf, sizeof(buf));

	tap->description = "sb_chop clears the buffer at full length";

	sb_write_str(&sb, "39");
	sb_chop(&sb, sb.len);

	ASSERT_EQ(sb.len, 0);
	ASSERT_EQ(sb.buf[0], 0);
	ASSERT_STREQ(sb.buf, "");
	return 0;
}

TEST_DEFINE_POINT(sb_trunc_mid)
{
	char buf[BUF_SIZE];
	struct strbuf sb = SB_INIT_PREALLOC(buf, sizeof(buf));

	tap->description = "sb_trunc shortens the buffer to the given length";

	sb_write_str(&sb, "Hatsune Miku");
	sb_trunc(&sb, 7);

	ASSERT_EQ(sb.len, 7);
	ASSERT_EQ(sb.buf[7], 0);
	ASSERT_STREQ(sb.buf, "Hatsune");
	return 0;
}

TEST_DEFINE_POINT(sb_trunc_zero)
{
	char buf[BUF_SIZE];
	struct strbuf sb = SB_INIT_PREALLOC(buf, sizeof(buf));

	tap->description = "sb_trunc clears the buffer at zero length";

	sb_write_str(&sb, "miku");
	sb_trunc(&sb, 0);

	ASSERT_EQ(sb.len, 0);
	ASSERT_EQ(sb.buf[0], 0);
	ASSERT_STREQ(sb.buf, "");
	return 0;
}

TEST_DEFINE_POINT(sb_trunc_current)
{
	char buf[BUF_SIZE];
	struct strbuf sb = SB_INIT_PREALLOC(buf, sizeof(buf));

	tap->description = "sb_trunc leaves the buffer unchanged at its length";

	sb_write_str(&sb, "miku");
	sb_trunc(&sb, sb.len);

	ASSERT_EQ(sb.len, 4);
	ASSERT_EQ(sb.buf[4], 0);
	ASSERT_STREQ(sb.buf, "miku");
	return 0;
}
