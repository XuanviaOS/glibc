/* Startup code for statically linked Hurd/AArch64 binaries.
   Copyright (C) 1998-2024 Free Software Foundation, Inc.
   This file is part of the GNU C Library.

   The GNU C Library is free software; you can redistribute it and/or
   modify it under the terms of the GNU Lesser General Public
   License as published by the Free Software Foundation; either
   version 2.1 of the License, or (at your option) any later version.

   The GNU C Library is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
   Lesser General Public License for more details.

   You should have received a copy of the GNU Lesser General Public
   License along with the GNU C Library; if not, see
   <https://www.gnu.org/licenses/>.  */

#include <sysdep.h>

/* This is the actual entry point for statically linked aarch64-gnu executables,
   the very first code to run in a process.  */

	.text
ENTRY(_start)
	/* Set up the initial stack frame.  */
	cfi_undefined (x30)
	mov	x29, #0
	mov	x30, #0

	mov	x0, sp
	bl	_hurd_stack_setup

	/* Jump to the regular entry point.  */
	mov	x0, #0
	b	_start1
END(_start)

#define _start _start1
#include <sysdeps/aarch64/start.S>
