#define __ASSEMBLY__ 1
#include <sysdep.h>

#ifdef __mips__
# include <entry.h>
# define HURD_STATIC_ENTRY ENTRY_POINT
#else
# define HURD_STATIC_ENTRY _start
#endif

	.text
ENTRY (HURD_STATIC_ENTRY)
#if defined __riscv
	.cfi_undefined ra
	.option push
	.option norelax
	lla	gp, __global_pointer$
	.option pop
	mv	a0, sp
	call	_hurd_stack_setup
	li	a0, 0
	j	_hurd_start1
#elif defined __loongarch64
	.cfi_undefined 1
	move	$a0, $sp
	bl	_hurd_stack_setup
	move	$a0, $zero
	b	_hurd_start1
#else
	.set push
	.set noreorder
	.cfi_undefined 31
	bal	1f
	nop
1:	.cpsetup $31, $0, 1b
	move	$4, $29
	dla	$25, _hurd_stack_setup
	jalr	$25
	nop
	dla	$25, _hurd_start1
	move	$31, $0
	jr	$25
	move	$2, $0
	.set pop
#endif
END (HURD_STATIC_ENTRY)

#if defined __riscv
# define _start _hurd_start1
# include <sysdeps/riscv/start.S>
#elif defined __loongarch64
# define _start _hurd_start1
# include <sysdeps/loongarch/start.S>
#else
# undef ENTRY_POINT
# define ENTRY_POINT _hurd_start1
# include <sysdeps/mips/start.S>
#endif
