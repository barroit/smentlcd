// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "unicode.h"

#include "assert.h"
#include "test.h"

TEST_DEFINE_POINT(uc_ismb1)
{
	unsigned int c;

	tap->description = "uc_ismb1 recognizes ASCII bytes";

	for (c = 0x00; c <= 0x7f; c++) {
		int ismb1 = uc_ismb1(c);
		int ismbcb = uc_ismbcb(c);
		int ismb2 = uc_ismb2(c);
		int ismb3 = uc_ismb3(c);
		int ismb4 = uc_ismb4(c);

		ASSERT_TRUE(ismb1);
		ASSERT_FALSE(ismbcb);
		ASSERT_FALSE(ismb2);
		ASSERT_FALSE(ismb3);
		ASSERT_FALSE(ismb4);
	}

	return 0;
}

TEST_DEFINE_POINT(uc_ismbcb)
{
	unsigned int c;

	tap->description = "uc_ismbcb recognizes UTF-8 continuation bytes";

	for (c = 0x80; c <= 0xbf; c++) {
		int ismb1 = uc_ismb1(c);
		int ismbcb = uc_ismbcb(c);
		int ismb2 = uc_ismb2(c);
		int ismb3 = uc_ismb3(c);
		int ismb4 = uc_ismb4(c);

		ASSERT_FALSE(ismb1);
		ASSERT_TRUE(ismbcb);
		ASSERT_FALSE(ismb2);
		ASSERT_FALSE(ismb3);
		ASSERT_FALSE(ismb4);
	}

	return 0;
}

TEST_DEFINE_POINT(uc_ismb2)
{
	unsigned int c;

	tap->description = "uc_ismb2 recognizes two-byte UTF-8 leading bytes";

	for (c = 0xc0; c <= 0xdf; c++) {
		int ismb1 = uc_ismb1(c);
		int ismbcb = uc_ismbcb(c);
		int ismb2 = uc_ismb2(c);
		int ismb3 = uc_ismb3(c);
		int ismb4 = uc_ismb4(c);

		ASSERT_FALSE(ismb1);
		ASSERT_FALSE(ismbcb);
		ASSERT_TRUE(ismb2);
		ASSERT_FALSE(ismb3);
		ASSERT_FALSE(ismb4);
	}

	return 0;
}

TEST_DEFINE_POINT(uc_ismb3)
{
	unsigned int c;

	tap->description = "uc_ismb3 recognizes three-byte UTF-8 leading bytes";

	for (c = 0xe0; c <= 0xef; c++) {
		int ismb1 = uc_ismb1(c);
		int ismbcb = uc_ismbcb(c);
		int ismb2 = uc_ismb2(c);
		int ismb3 = uc_ismb3(c);
		int ismb4 = uc_ismb4(c);

		ASSERT_FALSE(ismb1);
		ASSERT_FALSE(ismbcb);
		ASSERT_FALSE(ismb2);
		ASSERT_TRUE(ismb3);
		ASSERT_FALSE(ismb4);
	}

	return 0;
}

TEST_DEFINE_POINT(uc_ismb4)
{
	unsigned int c;

	tap->description = "uc_ismb4 recognizes four-byte UTF-8 leading bytes";

	for (c = 0xf0; c <= 0xf7; c++) {
		int ismb1 = uc_ismb1(c);
		int ismbcb = uc_ismbcb(c);
		int ismb2 = uc_ismb2(c);
		int ismb3 = uc_ismb3(c);
		int ismb4 = uc_ismb4(c);

		ASSERT_FALSE(ismb1);
		ASSERT_FALSE(ismbcb);
		ASSERT_FALSE(ismb2);
		ASSERT_FALSE(ismb3);
		ASSERT_TRUE(ismb4);
	}

	return 0;
}

TEST_DEFINE_POINT(uc_ismb_invalid)
{
	unsigned int c;

	tap->description = "UTF-8 byte classifiers reject bytes above 0xf7";

	for (c = 0xf8; c <= 0xff; c++) {
		int ismb1 = uc_ismb1(c);
		int ismbcb = uc_ismbcb(c);
		int ismb2 = uc_ismb2(c);
		int ismb3 = uc_ismb3(c);
		int ismb4 = uc_ismb4(c);

		ASSERT_FALSE(ismb1);
		ASSERT_FALSE(ismbcb);
		ASSERT_FALSE(ismb2);
		ASSERT_FALSE(ismb3);
		ASSERT_FALSE(ismb4);
	}

	return 0;
}

TEST_DEFINE_POINT(uc_iseoc_punct)
{
	const wchar_t punct[] = {
		0x0021,
		0x002c,
		0x002e,
		0x003f,
		0x2025,
		0x2026,
		0x3001,
		0x3002,
		0xff01,
		0xff0c,
		0xff0e,
		0xff1f,
	};
	size_t idx;

	tap->description = "uc_iseoc recognizes clause-ending punctuation";

	for (idx = 0; idx < sizeof(punct) / sizeof(punct[0]); idx++) {
		int iseoc = uc_iseoc(punct[idx]);

		ASSERT_TRUE(iseoc);
	}

	return 0;
}

TEST_DEFINE_POINT(uc_iseoc_non_punct)
{
	const wchar_t chars[] = {
		0x0020,
		0x003a,
		0x2024,
		0x2027,
		0x3000,
		0x3003,
		0xff02,
		0xff1e,
		0xff20,
	};
	size_t idx;

	tap->description = "uc_iseoc rejects other punctuation and spaces";

	for (idx = 0; idx < sizeof(chars) / sizeof(chars[0]); idx++) {
		int iseoc = uc_iseoc(chars[idx]);

		ASSERT_FALSE(iseoc);
	}

	return 0;
}

TEST_DEFINE_POINT(uc_iswide)
{
	const wchar_t chars[] = {
		0x1100,
		0x115f,
		0x231a,
		0x3041,
		0x3096,
		0xac00,
		0xd7a3,
		0xff01,
		0xff60,
	};
	size_t idx;

	tap->description = "uc_iswide recognizes wide characters";

	for (idx = 0; idx < sizeof(chars) / sizeof(chars[0]); idx++) {
		int iswide = uc_iswide(chars[idx]);

		ASSERT_TRUE(iswide);
	}

	return 0;
}

TEST_DEFINE_POINT(uc_iswide_narrow)
{
	const wchar_t chars[] = {
		0x0021,
		0x10ff,
		0x1160,
		0x231c,
		0x2e9a,
		0x3040,
		0x3097,
		0xa48d,
		0xd7a4,
		0xff61,
	};
	size_t idx;

	tap->description = "uc_iswide rejects narrow characters";

	for (idx = 0; idx < sizeof(chars) / sizeof(chars[0]); idx++) {
		int iswide = uc_iswide(chars[idx]);

		ASSERT_FALSE(iswide);
	}

	return 0;
}

TEST_DEFINE_POINT(uc_mbslen_empty)
{
	size_t len = uc_mbslen("");

	tap->description = "uc_mbslen returns zero for an empty string";

	ASSERT_EQ(len, 0);
	return 0;
}

TEST_DEFINE_POINT(uc_mbslen_utf8)
{
	const char s[] = {
		'A',
		'\xc2', '\xa2',
		'\xe3', '\x81', '\xbf',
		'\xf0', '\x9f', '\x98', '\x80',
		0,
	};
	size_t len = uc_mbslen(s);

	tap->description = "uc_mbslen counts characters in mixed UTF-8 text";

	ASSERT_EQ(len, 4);
	return 0;
}

TEST_DEFINE_POINT(uc_mbtowc_ascii)
{
	wchar_t wc = uc_mbtowc("A");

	tap->description = "uc_mbtowc decodes an ASCII character";

	ASSERT_EQ(wc, 0x41);
	return 0;
}

TEST_DEFINE_POINT(uc_mbtowc_2byte)
{
	const char seq[] = { '\xc2', '\xa2', 0 };
	wchar_t wc = uc_mbtowc(seq);

	tap->description = "uc_mbtowc decodes a two-byte UTF-8 sequence";

	ASSERT_EQ(wc, 0xa2);
	return 0;
}

TEST_DEFINE_POINT(uc_mbtowc_3byte)
{
	const char seq[] = { '\xe3', '\x81', '\xbf', 0 };
	wchar_t wc = uc_mbtowc(seq);

	tap->description = "uc_mbtowc decodes a three-byte UTF-8 sequence";

	ASSERT_EQ(wc, 0x307f);
	return 0;
}

TEST_DEFINE_POINT(uc_mbtowc_4byte)
{
	const char seq[] = { '\xf0', '\x9f', '\x98', '\x80', 0 };
	wchar_t wc = uc_mbtowc(seq);

	tap->description = "uc_mbtowc decodes a four-byte UTF-8 sequence";

	ASSERT_EQ(wc, 0x1f600);
	return 0;
}
