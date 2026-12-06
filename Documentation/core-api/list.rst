.. SPDX-License-Identifier: GPL-3.0-or-later

===================
Doubly Linked Lists
===================

include/list.h provides circular, doubly linked lists using embedded struct
list_head nodes.

The list head links to the first and last entries. In an empty list, both links
point to the head itself.

Entries are linked through a struct list_head member of their containing
structure.

Mutation Validation
===================

When CONFIG_VALIDATE_LIST_MUTATION is enabled, insertion checks for duplicate
nodes and link corruption, and deletion checks neighboring links.

Invalid mutations log a diagnostic message and abort the process.

API Reference
=============

.. kernel-doc:: /include/list.h
   :symbols: list_head

.. kernel-doc:: /include/list.h
   :module: list_init_macro
   :symbols: LIST_HEAD, LIST_HEAD_INIT

.. kernel-doc:: /include/list.h
   :symbols: list_head_init,
	     list_add,
	     list_add_tail,
	     list_del,
	     list_is_first,
	     list_is_last,
	     list_is_head,
	     list_is_empty,
	     list_foreach_entry,
	     list_foreach_entry_safe,
	     list_first_entry,
	     list_last_entry,
	     list_next_entry,
	     list_foreach,
	     list_entry_is_head,
	     list_entry,
