.. SPDX-License-Identifier: GPL-3.0-or-later

==============
String Buffers
==============

include/strbuf.h provides mutable string buffers with automatic growth or fixed
capacity.

Storage Modes
=============

SB_ALLOC enables automatic allocation and growth. SB_PREALLOC uses a
preallocated buffer with fixed capacity; writes that reach or exceed the
capacity (including the terminating NUL) are rejected without modifying the
buffer.

sb_destroy() and sb_reinit() free the buffer storage regardless of the mode.

API Reference
=============

.. kernel-doc:: /include/strbuf.h
   :symbols: strbuf

.. kernel-doc:: /include/strbuf.h
   :module: strbuf_init_macro
   :symbols: SB_INIT, SB_INIT_PREALLOC

.. kernel-doc:: /include/strbuf.h
   :symbols: SB_ALLOC, SB_PREALLOC

.. kernel-doc:: /include/strbuf.h
   :symbols: sb_init,
	     sb_destroy,
	     sb_reinit,
	     sb_chop,
	     sb_trunc,
	     sb_write_ch,
	     sb_write_str,
	     sb_vwritef,
	     sb_writef,
	     sb_write_ch_at,
	     sb_write_str_at,
	     sb_vwritef_at,
	     sb_writef_at,
