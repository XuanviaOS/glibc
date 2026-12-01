#include <sysdep.h>

ENTRY (_start)
	cfi_undefined (x30)
	mov	x29, #0
	mov	x30, #0
	mov	x0, sp
	bl	_dl_start
	.globl _dl_start_user
	.hidden _dl_start_user
	.type _dl_start_user, %function
_dl_start_user:
	bti	c
	mov	x21, x0
	adrp	x0, _rtld_local
	ldr	x0, [x0, #:lo12:_rtld_local]
	ldr	x1, [sp]
	add	x2, sp, #8
	add	x3, x2, x1, lsl #3
	add	x3, x3, #8
	bl	_dl_init
	adrp	x0, _dl_fini
	add	x0, x0, #:lo12:_dl_fini
	mov	x16, x21
	br	x16
	.size _dl_start_user, . - _dl_start_user
END (_start)
