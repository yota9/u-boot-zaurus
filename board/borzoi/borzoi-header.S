/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Borzoi u-boot relocator with zImage header
 *
 * Copyright (C) 2026 Vladislav Khmelevskii <och95v@gmail.com>
 */

	.arch	armv5te
	.text
	.globl	_start
_start:
	mov	r0, r0
	mov	r0, r0
	mov	r0, r0
	mov	r0, r0
	mov	r0, r0
	mov	r0, r0
	mov	r0, r0
	mov	r0, r0
	b	phase0			@ 0x20
	.word	0x016f2818		@ 0x24
	.word	0			@ 0x28
	.word	0x0013C000		@ 0x2c

phase0:
	adr	r3, _start
	adr	r9, off_stub_size
	ldr	r12, [r9]
	add	r4, r3, r12
	ldr	r5, [r4]
	add	r4, r4, #4

	adr	r9, off_dst
	ldr	r8, [r9]

	add	r6, r8, r5
	add	r7, r4, r5
	cmp	r6, r7
	movlo	r10, r7
	movhs	r10, r6
	add	r10, r10, #31
	bic	r10, r10, #31

phase1:
	cmp	r3, r10
	beq	phase1_skip
	mov	r11, r10
	mov	r9, r3
	mov	r6, r12
1:
	cmp	r6, #0
	beq	phase1_done
	ldrb	r7, [r9], #1
	strb	r7, [r11], #1
	sub	r6, r6, #1
	b	1b

phase1_done:
	mov	r9, #0
	mcr	p15, 0, r9, c7, c10, 4
	mcr	p15, 0, r9, c7, c7, 0
	adr	r9, off_phase2
	ldr	r6, [r9]
	add	r9, r10, r6
	mov	pc, r9

phase1_skip:
	b	phase2

phase2:
	cmp	r4, r8
	beq	p2_flush
	cmp	r8, r4
	blo	p2_forward

p2_backward:
	add	r4, r4, r5
	add	r8, r8, r5
1:
	cmp	r5, #0
	beq	p2_flush
	ldrb	r9, [r4, #-1]!
	strb	r9, [r8, #-1]!
	sub	r5, r5, #1
	b	1b

p2_forward:
1:
	cmp	r5, #0
	beq	p2_flush
	ldrb	r9, [r4], #1
	strb	r9, [r8], #1
	sub	r5, r5, #1
	b	1b

p2_flush:
	mov	r9, #0
	mcr	p15, 0, r9, c7, c10, 4
	mcr	p15, 0, r9, c7, c7, 0

do_jump:
	adr	r9, off_dst
	ldr	pc, [r9]

	.align	2
off_dst:
	.word	0xa0008000
off_stub_size:
	.word	image_end - _start
off_phase2:
	.word	phase2 - _start

	.align	4
image_end:
