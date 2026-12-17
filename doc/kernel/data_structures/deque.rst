.. _sys_deque:

Deque
#####

.. contents::
  :local:
  :depth: 2

Overview
********

A deque (double-ended queue) stores fixed size elements in a user provided buffer and allows
adding and removing elements at both the front and the back in constant time. It is implemented as
a circular buffer and is defined entirely in :zephyr_file:`include/zephyr/sys/deque.h`.

Elements are copied into the buffer when added and copied out when removed. Capacity and element
size are limited to 65535.

Concurrency
===========

The deque API provides no concurrency control. Protect a deque shared between threads or with
interrupt handlers with an appropriate synchronization mechanism.

Instantiation & Usage
*********************

A deque is defined statically with :c:macro:`SYS_DEQUE_DEFINE` or
:c:macro:`SYS_DEQUE_DEFINE_STATIC`, or initialized at runtime with :c:func:`sys_deque_init`.

.. code-block:: c

   SYS_DEQUE_DEFINE(my_deque, sizeof(struct my_item), 8);

   /* equivalent to */

   static uint8_t buffer[sizeof(struct my_item) * 8];
   static struct sys_deque my_deque;

   void init_fn(void)
   {
           sys_deque_init(&my_deque, buffer, sizeof(buffer), sizeof(struct my_item));
   }

Elements are added with :c:func:`sys_deque_push_back` and :c:func:`sys_deque_push_front`, which
return ``-ENOSPC`` when the deque is full, and removed with :c:func:`sys_deque_pop_front` and
:c:func:`sys_deque_pop_back`, which return ``-ENOENT`` when it is empty.

.. code-block:: c

   struct my_item item = { ... };

   if (sys_deque_push_back(&my_deque, &item) != 0) {
           /* deque is full */
   }

   if (sys_deque_pop_front(&my_deque, &item) != 0) {
           /* deque is empty */
   }

:c:func:`sys_deque_peek_front` and :c:func:`sys_deque_peek_back` copy the element at either end out
without removing it. Elements in the middle are not accessible. Since elements are only ever
accessed through copies, the buffer needs no alignment beyond that of a byte array.

API Reference
*************

.. doxygengroup:: sys_deque_apis
