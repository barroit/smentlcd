// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "strlist.h"

#include "assert.h"
#include "test.h"

TEST_DEFINE_POINT(sl_init_default)
{
	struct strlist sl attr_cleanup(sl_destroy);
	char *str attr_cleanup(test_free) = NULL;
	size_t nr;

	tap->description = "sl_init defaults to copying strings";

	sl_init(&sl, 0);

	nr = sl_push(&sl, "miku");
	ASSERT_EQ(nr, SIZE_MAX);
	ASSERT_EQ(sl.items, 1);

	str = sl_pop(&sl);
	ASSERT_STREQ(str, "miku");
	ASSERT_EQ(sl.items, 0);
	return 0;
}

TEST_DEFINE_POINT(sl_push)
{
	struct strlist sl attr_cleanup(sl_destroy);
	char *first attr_cleanup(test_free) = NULL;
	char *second attr_cleanup(test_free) = NULL;
	char *extra attr_cleanup(test_free) = NULL;
	size_t nr;

	tap->description = "sl_push inserts strings at the front";

	sl_init(&sl, SL_USE_CP | SL_RET_LEN);

	nr = sl_push(&sl, "miku");
	ASSERT_EQ(nr, 4);

	nr = sl_push(&sl, "rin");
	ASSERT_EQ(nr, 3);
	ASSERT_EQ(sl.items, 2);

	first = sl_pop(&sl);
	ASSERT_STREQ(first, "rin");

	second = sl_pop(&sl);
	ASSERT_STREQ(second, "miku");

	extra = sl_pop(&sl);
	ASSERT_NULL(extra);
	ASSERT_EQ(sl.items, 0);
	return 0;
}

TEST_DEFINE_POINT(sl_push_back)
{
	struct strlist sl attr_cleanup(sl_destroy);
	char *first attr_cleanup(test_free) = NULL;
	char *second attr_cleanup(test_free) = NULL;
	char *extra attr_cleanup(test_free) = NULL;
	size_t nr;

	tap->description = "sl_push_back inserts strings at the back";

	sl_init(&sl, SL_USE_CP | SL_RET_LEN);

	nr = sl_push_back(&sl, "miku");
	ASSERT_EQ(nr, 4);

	nr = sl_push_back(&sl, "rin");
	ASSERT_EQ(nr, 3);
	ASSERT_EQ(sl.items, 2);

	first = sl_pop(&sl);
	ASSERT_STREQ(first, "miku");

	second = sl_pop(&sl);
	ASSERT_STREQ(second, "rin");

	extra = sl_pop(&sl);
	ASSERT_NULL(extra);
	ASSERT_EQ(sl.items, 0);
	return 0;
}

TEST_DEFINE_POINT(sl_use_ref)
{
	struct strlist sl attr_cleanup(sl_destroy);
	const char miku[] = "miku";
	const char rin[] = "rin";
	char *str;
	size_t nr;

	tap->description = "sl_pop returns original pointers in reference mode";

	sl_init(&sl, SL_USE_REF | SL_RET_LEN);

	nr = sl_push_back(&sl, miku);
	ASSERT_EQ(nr, 4);

	nr = sl_push_back(&sl, rin);
	ASSERT_EQ(nr, 3);

	str = sl_pop(&sl);
	ASSERT_PTR_EQ(str, miku);
	ASSERT_STREQ(str, "miku");

	str = sl_pop(&sl);
	ASSERT_PTR_EQ(str, rin);
	ASSERT_STREQ(str, "rin");

	ASSERT_EQ(sl.items, 0);
	return 0;
}

TEST_DEFINE_POINT(sl_use_ref_pop_dup)
{
	struct strlist sl attr_cleanup(sl_destroy);
	char miku[] = "miku";
	char *str;
	char *copy attr_cleanup(test_free) = NULL;

	tap->description = "SL_POP_DUP duplicates referenced strings on pop";

	sl_init(&sl, SL_USE_REF | SL_POP_DUP);
	sl_push_back(&sl, miku);

	str = sl_pop(&sl);
	ASSERT_PTR_NE(str, miku);
	copy = str;
	miku[0] = 'M';
	ASSERT_STREQ(copy, "miku");
	ASSERT_EQ(sl.items, 0);
	return 0;
}

TEST_DEFINE_POINT(sl_use_sb)
{
	struct strlist sl attr_cleanup(sl_destroy);
	char *str;
	size_t nr;

	tap->description = "strlist reuses its buffer in SL_USE_SB mode";

	sl_init(&sl, SL_USE_SB | SL_RET_LEN);

	nr = sl_push_back(&sl, "miku");
	ASSERT_EQ(nr, 4);

	str = sl_pop(&sl);
	ASSERT_STREQ(str, "miku");

	nr = sl_push_back(&sl, "rin");
	ASSERT_EQ(nr, 3);

	str = sl_pop(&sl);
	ASSERT_STREQ(str, "rin");
	ASSERT_EQ(sl.items, 0);
	return 0;
}

TEST_DEFINE_POINT(sl_use_sb_pop_dup)
{
	struct strlist sl attr_cleanup(sl_destroy);
	char *str attr_cleanup(test_free) = NULL;

	tap->description = "SL_POP_DUP duplicates buffered strings on pop";

	sl_init(&sl, SL_USE_SB | SL_POP_DUP);
	sl_push_back(&sl, "miku");

	str = sl_pop(&sl);
	ASSERT_STREQ(str, "miku");
	ASSERT_EQ(sl.items, 0);

	sl_push_back(&sl, "rin");
	ASSERT_EQ(sl.items, 1);
	ASSERT_STREQ(str, "miku");
	return 0;
}

TEST_DEFINE_POINT(sl_read_line_plain)
{
	struct strlist sl attr_cleanup(sl_destroy);
	char *str attr_cleanup(test_free) = NULL;
	char *extra attr_cleanup(test_free) = NULL;

	tap->description = "sl_read_line does not wrap a short line";

	sl_init(&sl, SL_USE_CP);
	sl_read_line(&sl, "Hatsune Miku", 80);

	ASSERT_EQ(sl.items, 1);

	str = sl_pop(&sl);
	ASSERT_STREQ(str, "Hatsune Miku");

	extra = sl_pop(&sl);
	ASSERT_NULL(extra);
	ASSERT_EQ(sl.items, 0);
	return 0;
}

TEST_DEFINE_POINT(sl_read_line_wrap_word)
{
	struct strlist sl attr_cleanup(sl_destroy);
	char *first attr_cleanup(test_free) = NULL;
	char *second attr_cleanup(test_free) = NULL;
	char *extra attr_cleanup(test_free) = NULL;

	tap->description = "sl_read_line splits a long word at the width limit";

	sl_init(&sl, SL_USE_CP);
	sl_read_line(&sl, "HatsuneMiku", 7);

	ASSERT_EQ(sl.items, 2);

	first = sl_pop(&sl);
	ASSERT_STREQ(first, "Hatsune");

	second = sl_pop(&sl);
	ASSERT_STREQ(second, "Miku");

	extra = sl_pop(&sl);
	ASSERT_NULL(extra);
	ASSERT_EQ(sl.items, 0);
	return 0;
}

TEST_DEFINE_POINT(sl_read_line_wrap_space)
{
	struct strlist sl attr_cleanup(sl_destroy);
	char *first attr_cleanup(test_free) = NULL;
	char *second attr_cleanup(test_free) = NULL;
	char *extra attr_cleanup(test_free) = NULL;

	tap->description = "sl_read_line wraps lines at spaces";

	sl_init(&sl, SL_USE_CP);
	sl_read_line(&sl, "one two three", 7);

	ASSERT_EQ(sl.items, 2);

	first = sl_pop(&sl);
	ASSERT_STREQ(first, "one two");

	second = sl_pop(&sl);
	ASSERT_STREQ(second, "three");

	extra = sl_pop(&sl);
	ASSERT_NULL(extra);
	ASSERT_EQ(sl.items, 0);
	return 0;
}

TEST_DEFINE_POINT(sl_read_line_wrap_eoc)
{
	struct strlist sl attr_cleanup(sl_destroy);
	char *first attr_cleanup(test_free) = NULL;
	char *second attr_cleanup(test_free) = NULL;
	char *extra attr_cleanup(test_free) = NULL;

	tap->description = "sl_read_line wraps after a period";

	sl_init(&sl, SL_USE_CP);
	sl_read_line(&sl, "one.two", 4);

	ASSERT_EQ(sl.items, 2);

	first = sl_pop(&sl);
	ASSERT_STREQ(first, "one.");

	second = sl_pop(&sl);
	ASSERT_STREQ(second, "two");

	extra = sl_pop(&sl);
	ASSERT_NULL(extra);
	ASSERT_EQ(sl.items, 0);
	return 0;
}

TEST_DEFINE_POINT(sl_read_line_wrap_eoc_overflow)
{
	struct strlist sl attr_cleanup(sl_destroy);
	char *first attr_cleanup(test_free) = NULL;
	char *second attr_cleanup(test_free) = NULL;
	char *extra attr_cleanup(test_free) = NULL;

	tap->description = "sl_read_line wraps when a period exceeds the width";

	sl_init(&sl, SL_USE_CP);
	sl_read_line(&sl, "one two.", 7);

	ASSERT_EQ(sl.items, 2);

	first = sl_pop(&sl);
	ASSERT_STREQ(first, "one");

	second = sl_pop(&sl);
	ASSERT_STREQ(second, "two.");

	extra = sl_pop(&sl);
	ASSERT_NULL(extra);
	ASSERT_EQ(sl.items, 0);
	return 0;
}

TEST_DEFINE_POINT(sl_read_line_wrap_utf8)
{
	const char text[] = {
		'a', 'a',
		'\xef', '\xbc', '\x81',
		'b', 'b',
		0,
	};
	const char expect[] = {
		'a', 'a',
		'\xef', '\xbc', '\x81',
		0,
	};
	struct strlist sl attr_cleanup(sl_destroy);
	char *first attr_cleanup(test_free) = NULL;
	char *second attr_cleanup(test_free) = NULL;
	char *extra attr_cleanup(test_free) = NULL;

	tap->description = "sl_read_line wraps after fullwidth punctuation";

	sl_init(&sl, SL_USE_CP);
	sl_read_line(&sl, text, 4);

	ASSERT_EQ(sl.items, 2);

	first = sl_pop(&sl);
	ASSERT_STREQ(first, expect);

	second = sl_pop(&sl);
	ASSERT_STREQ(second, "bb");

	extra = sl_pop(&sl);
	ASSERT_NULL(extra);
	ASSERT_EQ(sl.items, 0);
	return 0;
}

TEST_DEFINE_POINT(sl_read_line_wrap_wide)
{
	struct strlist sl attr_cleanup(sl_destroy);
	char *first attr_cleanup(test_free) = NULL;
	char *second attr_cleanup(test_free) = NULL;
	char *extra attr_cleanup(test_free) = NULL;

	tap->description = "sl_read_line counts wide characters as two columns";

	sl_init(&sl, SL_USE_CP);
	sl_read_line(&sl, "aaみb", 4);

	ASSERT_EQ(sl.items, 2);

	first = sl_pop(&sl);
	ASSERT_STREQ(first, "aaみ");

	second = sl_pop(&sl);
	ASSERT_STREQ(second, "b");

	extra = sl_pop(&sl);
	ASSERT_NULL(extra);
	ASSERT_EQ(sl.items, 0);
	return 0;
}

TEST_DEFINE_POINT(sl_to_argv_empty)
{
	struct strlist sl attr_cleanup(sl_destroy);
	char **argv attr_cleanup(test_free) = NULL;

	tap->description = "sl_to_argv returns an empty array on empty list";

	sl_init(&sl, SL_USE_CP);
	argv = sl_to_argv(&sl);
	ASSERT_NOT_NULL(argv);
	ASSERT_NULL(argv[0]);
	ASSERT_EQ(sl.items, 0);
	return 0;
}

TEST_DEFINE_POINT(sl_to_argv_cp)
{
	struct strlist sl attr_cleanup(sl_destroy);
	char **argv attr_cleanup(test_free) = NULL;
	char *first attr_cleanup(test_free) = NULL;
	char *second attr_cleanup(test_free) = NULL;

	tap->description = "sl_to_argv returns copied strings in list order";

	sl_init(&sl, SL_USE_CP);
	sl_push_back(&sl, "miku");
	sl_push_back(&sl, "rin");

	argv = sl_to_argv(&sl);
	ASSERT_NOT_NULL(argv);
	first = argv[0];
	second = argv[1];
	ASSERT_STREQ(first, "miku");
	ASSERT_STREQ(second, "rin");
	ASSERT_NULL(argv[2]);
	ASSERT_EQ(sl.items, 0);
	return 0;
}

TEST_DEFINE_POINT(sl_to_argv_ref)
{
	struct strlist sl attr_cleanup(sl_destroy);
	const char miku[] = "miku";
	const char rin[] = "rin";
	char **argv attr_cleanup(test_free) = NULL;

	tap->description = "sl_to_argv returns original pointers";

	sl_init(&sl, SL_USE_REF);
	sl_push_back(&sl, miku);
	sl_push_back(&sl, rin);

	argv = sl_to_argv(&sl);
	ASSERT_PTR_EQ(argv[0], miku);
	ASSERT_PTR_EQ(argv[1], rin);
	ASSERT_NULL(argv[2]);
	ASSERT_EQ(sl.items, 0);
	return 0;
}
