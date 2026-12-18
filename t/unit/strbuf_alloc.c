// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "strbuf.h"

#include "assert.h"
#include "test.h"

#include <string.h>

TEST_DEFINE_POINT(sb_reinit)
{
	struct strbuf sb attr_cleanup(sb_destroy) = SB_INIT();
	size_t nr;

	tap->description = "sb_reinit clears the buffer and switches modes";

	nr = sb_write_str(&sb, "miku");
	ASSERT_EQ(nr, 4);

	sb_reinit(&sb, SB_PREALLOC);

	ASSERT_NULL(sb.buf);
	ASSERT_EQ(sb.len, 0);
	ASSERT_EQ(sb.cap, 0);
	ASSERT_EQ(sb.mode, SB_PREALLOC);
	return 0;
}

TEST_DEFINE_POINT(sb_write_ch_at_alloc)
{
	struct strbuf sb attr_cleanup(sb_destroy) = SB_INIT();
	size_t nr;

	tap->description = "sb_write_ch_at allocates storage on first write";

	nr = sb_write_ch_at(&sb, 0, 'm');
	ASSERT_EQ(nr, 1);
	ASSERT_NOT_NULL(sb.buf);
	ASSERT_EQ(sb.len, 1);
	ASSERT_GT(sb.cap, sb.len);
	ASSERT_EQ(sb.buf[1], 0);
	ASSERT_STREQ(sb.buf, "m");
	return 0;
}

TEST_DEFINE_POINT(sb_write_ch_at_grow)
{
	struct strbuf sb attr_cleanup(sb_destroy) = {
		.buf = strdup("mik"),
		.len = 3,
		.cap = 4,
		.mode = SB_ALLOC,
	};
	size_t nr;

	tap->description = "sb_write_ch_at grows the buffer on append";

	ASSERT_NOT_NULL(sb.buf);

	nr = sb_write_ch_at(&sb, sb.len, 'u');
	ASSERT_EQ(nr, 1);
	ASSERT_EQ(sb.len, 4);
	ASSERT_GT(sb.cap, sb.len);
	ASSERT_EQ(sb.buf[4], 0);
	ASSERT_STREQ(sb.buf, "miku");
	return 0;
}

TEST_DEFINE_POINT(sb_write_str_at_alloc)
{
	struct strbuf sb attr_cleanup(sb_destroy) = SB_INIT();
	size_t nr;

	tap->description = "sb_write_str_at allocates storage on first write";

	nr = sb_write_str_at(&sb, 0, "miku");
	ASSERT_EQ(nr, 4);
	ASSERT_NOT_NULL(sb.buf);
	ASSERT_EQ(sb.len, 4);
	ASSERT_GT(sb.cap, sb.len);
	ASSERT_EQ(sb.buf[4], 0);
	ASSERT_STREQ(sb.buf, "miku");
	return 0;
}

TEST_DEFINE_POINT(sb_write_str_at_grow)
{
	struct strbuf sb attr_cleanup(sb_destroy) = {
		.buf = strdup("Hatsune"),
		.len = 7,
		.cap = 8,
		.mode = SB_ALLOC,
	};
	size_t nr;

	tap->description = "sb_write_str_at grows the buffer on append";

	ASSERT_NOT_NULL(sb.buf);

	nr = sb_write_str_at(&sb, sb.len, " Miku");
	ASSERT_EQ(nr, 5);
	ASSERT_EQ(sb.len, 12);
	ASSERT_GT(sb.cap, sb.len);
	ASSERT_EQ(sb.buf[12], 0);
	ASSERT_STREQ(sb.buf, "Hatsune Miku");
	return 0;
}

TEST_DEFINE_POINT(sb_writef_at_alloc)
{
	struct strbuf sb attr_cleanup(sb_destroy) = SB_INIT();
	size_t nr;

	tap->description = "sb_writef_at allocates storage on first write";

	nr = sb_writef_at(&sb, 0, "%d", 39);
	ASSERT_EQ(nr, 2);
	ASSERT_NOT_NULL(sb.buf);
	ASSERT_EQ(sb.len, 2);
	ASSERT_GT(sb.cap, sb.len);
	ASSERT_EQ(sb.buf[2], 0);
	ASSERT_STREQ(sb.buf, "39");
	return 0;
}

TEST_DEFINE_POINT(sb_writef_at_grow)
{
	struct strbuf sb attr_cleanup(sb_destroy) = {
		.buf = strdup("Hatsune"),
		.len = 7,
		.cap = 8,
		.mode = SB_ALLOC,
	};
	size_t nr;

	tap->description = "sb_writef_at grows the buffer on append";

	ASSERT_NOT_NULL(sb.buf);

	nr = sb_writef_at(&sb, sb.len, " %s", "Miku");
	ASSERT_EQ(nr, 5);
	ASSERT_EQ(sb.len, 12);
	ASSERT_GT(sb.cap, sb.len);
	ASSERT_EQ(sb.buf[12], 0);
	ASSERT_STREQ(sb.buf, "Hatsune Miku");
	return 0;
}
