// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Copyright 2026 Jiamu Sun <39@barroit.sh>
 */

#include "list.h"

#include "assert.h"
#include "test.h"

struct item {
	int value;
	struct list_head list;
};

TEST_DEFINE_POINT(list_head_init)
{
	struct list_head head = { 0 };
	int empty;

	tap->description = "list_head_init creates an empty list";

	list_head_init(&head);

	empty = list_is_empty(&head);
	ASSERT_TRUE(empty);
	ASSERT_PTR_EQ(head.next, &head);
	ASSERT_PTR_EQ(head.prev, &head);
	return 0;
}

TEST_DEFINE_POINT(list_add)
{
	LIST_HEAD(head);
	struct list_head first;
	struct list_head last;
	int empty;
	int is_first;
	int is_last;

	tap->description = "list_add inserts an entry at the front";

	list_add(&last, &head);
	list_add(&first, &head);

	empty = list_is_empty(&head);
	ASSERT_FALSE(empty);
	ASSERT_PTR_EQ(head.next, &first);
	ASSERT_PTR_EQ(head.prev, &last);
	ASSERT_PTR_EQ(first.next, &last);
	ASSERT_PTR_EQ(last.prev, &first);

	is_first = list_is_first(&first, &head);
	ASSERT_TRUE(is_first);
	is_last = list_is_last(&first, &head);
	ASSERT_FALSE(is_last);

	is_first = list_is_first(&last, &head);
	ASSERT_FALSE(is_first);
	is_last = list_is_last(&last, &head);
	ASSERT_TRUE(is_last);
	return 0;
}

TEST_DEFINE_POINT(list_add_tail)
{
	LIST_HEAD(head);
	struct list_head first;
	struct list_head last;

	tap->description = "list_add_tail inserts an entry at the back";

	list_add_tail(&first, &head);
	list_add_tail(&last, &head);

	ASSERT_PTR_EQ(head.next, &first);
	ASSERT_PTR_EQ(head.prev, &last);
	ASSERT_PTR_EQ(first.prev, &head);
	ASSERT_PTR_EQ(first.next, &last);
	ASSERT_PTR_EQ(last.prev, &first);
	ASSERT_PTR_EQ(last.next, &head);
	return 0;
}

TEST_DEFINE_POINT(list_del_only)
{
	LIST_HEAD(head);
	struct list_head entry;
	int empty;

	tap->description = "list_del empties a list with one entry";

	list_add(&entry, &head);
	list_del(&entry);

	empty = list_is_empty(&head);
	ASSERT_TRUE(empty);
	ASSERT_PTR_EQ(head.prev, &head);
	ASSERT_PTR_EQ(entry.next, POISON_ADDR_1);
	ASSERT_PTR_EQ(entry.prev, POISON_ADDR_2);
	return 0;
}

TEST_DEFINE_POINT(list_del_middle)
{
	LIST_HEAD(head);
	struct list_head first;
	struct list_head middle;
	struct list_head last;

	tap->description = "list_del links the neighbors of the removed entry";

	list_add_tail(&first, &head);
	list_add_tail(&middle, &head);
	list_add_tail(&last, &head);
	list_del(&middle);

	ASSERT_PTR_EQ(first.next, &last);
	ASSERT_PTR_EQ(last.prev, &first);
	ASSERT_PTR_EQ(head.next, &first);
	ASSERT_PTR_EQ(head.prev, &last);
	return 0;
}

TEST_DEFINE_POINT(list_entry)
{
	LIST_HEAD(head);
	struct item first;
	struct item last;
	struct item *pos;

	tap->description = "list entry macros return the containing structure";

	list_add_tail(&first.list, &head);
	list_add_tail(&last.list, &head);

	pos = list_first_entry(&head, struct item, list);
	ASSERT_PTR_EQ(pos, &first);

	pos = list_next_entry(&first, list);
	ASSERT_PTR_EQ(pos, &last);

	pos = list_last_entry(&head, struct item, list);
	ASSERT_PTR_EQ(pos, &last);
	return 0;
}

TEST_DEFINE_POINT(list_foreach_empty)
{
	LIST_HEAD(head);
	struct list_head *pos;
	int visited = 0;
	int empty;

	tap->description = "list_foreach skips an empty list";

	empty = list_is_empty(&head);
	ASSERT_TRUE(empty);
	ASSERT_PTR_EQ(head.prev, &head);

	list_foreach(pos, &head) {
		visited = 1;
		break;
	}

	ASSERT_FALSE(visited);
	return 0;
}

TEST_DEFINE_POINT(list_foreach)
{
	LIST_HEAD(head);
	struct list_head nodes[2];
	struct list_head *pos;
	int count = 0;

	tap->description = "list_foreach visits nodes from first to last";

	list_add_tail(&nodes[0], &head);
	list_add_tail(&nodes[1], &head);

	list_foreach(pos, &head) {
		ASSERT_LT(count, 2);
		ASSERT_PTR_EQ(pos, &nodes[count]);
		count++;
	}

	ASSERT_EQ(count, 2);
	return 0;
}

TEST_DEFINE_POINT(list_foreach_entry)
{
	LIST_HEAD(head);
	struct item first = { .value = 1 };
	struct item last = { .value = 2 };
	struct item *pos;
	int count = 0;

	tap->description = "list_foreach_entry visits entries in list order";

	list_add_tail(&first.list, &head);
	list_add_tail(&last.list, &head);

	list_foreach_entry(pos, &head, list) {
		count++;
		ASSERT_EQ(pos->value, count);
	}

	ASSERT_EQ(count, 2);
	return 0;
}

TEST_DEFINE_POINT(list_foreach_entry_safe)
{
	LIST_HEAD(head);
	struct item first;
	struct item last;
	struct item *pos;
	struct item *tmp;
	int count = 0;
	int empty;

	tap->description = "list_foreach_entry_safe allows entry removal";

	list_add_tail(&first.list, &head);
	list_add_tail(&last.list, &head);

	list_foreach_entry_safe(pos, tmp, &head, list) {
		list_del(&pos->list);
		count++;
	}

	ASSERT_EQ(count, 2);
	empty = list_is_empty(&head);
	ASSERT_TRUE(empty);
	ASSERT_PTR_EQ(head.prev, &head);
	return 0;
}
