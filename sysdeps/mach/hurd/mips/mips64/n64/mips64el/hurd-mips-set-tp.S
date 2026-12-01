#include <sysdep.h>
#include <hurd-mips-thread-state.h>

#define HURD_MIPS_STATE_FRAME ((HURD_MIPS_STATE_SIZE + 15) & -16)

	.text
	.hidden __hurd_mips_set_tp
ENTRY (__hurd_mips_set_tp)
	.set push
	.set noreorder
	daddiu	$29, $29, -HURD_MIPS_STATE_FRAME
	cfi_adjust_cfa_offset (HURD_MIPS_STATE_FRAME)
	move	$8, $29
	daddiu	$9, $29, HURD_MIPS_STATE_FRAME
1:	sd	$0, 0($8)
	daddiu	$8, $8, 8
	bne	$8, $9, 1b
	nop
	sd	$16, HURD_MIPS_STATE_R16($29)
	sd	$17, HURD_MIPS_STATE_R17($29)
	sd	$18, HURD_MIPS_STATE_R18($29)
	sd	$19, HURD_MIPS_STATE_R19($29)
	sd	$20, HURD_MIPS_STATE_R20($29)
	sd	$21, HURD_MIPS_STATE_R21($29)
	sd	$22, HURD_MIPS_STATE_R22($29)
	sd	$23, HURD_MIPS_STATE_R23($29)
	sd	$28, HURD_MIPS_STATE_GP($29)
	sd	$9, HURD_MIPS_STATE_SP($29)
	sd	$30, HURD_MIPS_STATE_FP($29)
	sd	$31, HURD_MIPS_STATE_RA($29)
	sd	$4, HURD_MIPS_STATE_TP($29)
	bal	2f
	nop
2:	daddiu	$8, $31, 3f-2b
	sd	$8, HURD_MIPS_STATE_PC($29)
	li	$2, -77
	li	$4, HURD_MIPS_STATE_FLAVOR
	move	$5, $29
	li	$6, HURD_MIPS_STATE_COUNT
	syscall
	ld	$31, HURD_MIPS_STATE_RA($29)
	daddiu	$29, $29, HURD_MIPS_STATE_FRAME
	cfi_adjust_cfa_offset (-HURD_MIPS_STATE_FRAME)
3:	jr	$31
	nop
	.set pop
END (__hurd_mips_set_tp)
