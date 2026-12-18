// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "strutil.h"

#include "assert.h"
#include "test.h"

TEST_DEFINE_POINT(strskip_prefix)
{
	const char s[] = "Hatsune Miku";
	const char *res = str_skip(s, "Hatsune ");

	tap->description = "str_skip returns the text after a matching prefix";

	ASSERT_PTR_EQ(res, s + 8);
	ASSERT_STREQ(res, "Miku");
	return 0;
}

TEST_DEFINE_POINT(strskip_empty)
{
	const char s[] = "miku";
	const char *res = str_skip(s, "");

	tap->description = "str_skip returns the input for an empty prefix";

	ASSERT_PTR_EQ(res, s);
	ASSERT_STREQ(res, "miku");
	return 0;
}

TEST_DEFINE_POINT(strskip_mismatch)
{
	const char s[] = "miku";
	const char *res = str_skip(s, "rin");

	tap->description = "str_skip returns NULL on a prefix mismatch";

	ASSERT_NULL(res);
	return 0;
}

TEST_DEFINE_POINT(strskip_short)
{
	const char s[] = "mi";
	const char *res = str_skip(s, "miku");

	tap->description = "str_skip rejects a prefix longer than the string";

	ASSERT_NULL(res);
	return 0;
}

TEST_DEFINE_POINT(strskip2_prefix)
{
	const char s[] = "Hatsune Miku";
	const char *res;
	int err;

	tap->description = "str_skip2 stores the text after a matching prefix";

	err = str_skip2(s, "Hatsune ", &res);

	ASSERT_EQ(err, 0);
	ASSERT_PTR_EQ(res, s + 8);
	ASSERT_STREQ(res, "Miku");
	return 0;
}

TEST_DEFINE_POINT(strskip2_mismatch)
{
	const char s[] = "miku";
	const char *res = s;
	int err;

	tap->description = "str_skip2 leaves the result unchanged on mismatch";

	err = str_skip2(s, "rin", &res);

	ASSERT_EQ(err, -1);
	ASSERT_PTR_EQ(res, s);
	return 0;
}

TEST_DEFINE_POINT(str_seek_suffix_repeated)
{
	const char s[] = "miku.tar.gz";
	const char *res = str_seek_suffix(s, '.');

	tap->description = "str_seek_suffix uses the last delimiter";

	ASSERT_PTR_EQ(res, s + 9);
	ASSERT_STREQ(res, "gz");
	return 0;
}

TEST_DEFINE_POINT(str_seek_suffix_missing)
{
	const char *res = str_seek_suffix("miku", '.');

	tap->description = "str_seek_suffix returns NULL without a delimiter";

	ASSERT_NULL(res);
	return 0;
}

TEST_DEFINE_POINT(str_seek_suffix_empty)
{
	const char *res = str_seek_suffix("miku.tar.", '.');

	tap->description = "str_seek_suffix returns NULL for an empty suffix";

	ASSERT_NULL(res);
	return 0;
}
