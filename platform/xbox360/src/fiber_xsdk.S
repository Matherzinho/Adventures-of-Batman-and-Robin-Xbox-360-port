/* fiber_xsdk.S - troca de contexto cooperativa para o xsdk (PowerPC 32/64 do Xbox 360).
 * fiber_swap(from, to): salva r1, LR, CR, r2, r14-r31, f14-f31 e v20-v31 em *from e carrega de *to.
 * Nunca toca em r13 (PCR do kernel). O contexto tem de estar alinhado a 16 bytes (stvx/lvx).
 *   0: r1   8: lr   16: cr   24: r2   32..175: r14..r31   176..319: f14..f31   320..511: v20..v31
 */
	.text
	.globl	fiber_swap
	.type	fiber_swap, @function
fiber_swap:
	mflr	0
	std	1, 0(3)
	std	0, 8(3)
	mfcr	0
	std	0, 16(3)
	std	2, 24(3)
	std	14, 32(3)
	std	15, 40(3)
	std	16, 48(3)
	std	17, 56(3)
	std	18, 64(3)
	std	19, 72(3)
	std	20, 80(3)
	std	21, 88(3)
	std	22, 96(3)
	std	23, 104(3)
	std	24, 112(3)
	std	25, 120(3)
	std	26, 128(3)
	std	27, 136(3)
	std	28, 144(3)
	std	29, 152(3)
	std	30, 160(3)
	std	31, 168(3)
	stfd	14, 176(3)
	stfd	15, 184(3)
	stfd	16, 192(3)
	stfd	17, 200(3)
	stfd	18, 208(3)
	stfd	19, 216(3)
	stfd	20, 224(3)
	stfd	21, 232(3)
	stfd	22, 240(3)
	stfd	23, 248(3)
	stfd	24, 256(3)
	stfd	25, 264(3)
	stfd	26, 272(3)
	stfd	27, 280(3)
	stfd	28, 288(3)
	stfd	29, 296(3)
	stfd	30, 304(3)
	stfd	31, 312(3)
	li	5, 320
	stvx	20, 3, 5
	li	5, 336
	stvx	21, 3, 5
	li	5, 352
	stvx	22, 3, 5
	li	5, 368
	stvx	23, 3, 5
	li	5, 384
	stvx	24, 3, 5
	li	5, 400
	stvx	25, 3, 5
	li	5, 416
	stvx	26, 3, 5
	li	5, 432
	stvx	27, 3, 5
	li	5, 448
	stvx	28, 3, 5
	li	5, 464
	stvx	29, 3, 5
	li	5, 480
	stvx	30, 3, 5
	li	5, 496
	stvx	31, 3, 5
	/* carrega de *to (r4) */
	li	5, 320
	lvx	20, 4, 5
	li	5, 336
	lvx	21, 4, 5
	li	5, 352
	lvx	22, 4, 5
	li	5, 368
	lvx	23, 4, 5
	li	5, 384
	lvx	24, 4, 5
	li	5, 400
	lvx	25, 4, 5
	li	5, 416
	lvx	26, 4, 5
	li	5, 432
	lvx	27, 4, 5
	li	5, 448
	lvx	28, 4, 5
	li	5, 464
	lvx	29, 4, 5
	li	5, 480
	lvx	30, 4, 5
	li	5, 496
	lvx	31, 4, 5
	lfd	14, 176(4)
	lfd	15, 184(4)
	lfd	16, 192(4)
	lfd	17, 200(4)
	lfd	18, 208(4)
	lfd	19, 216(4)
	lfd	20, 224(4)
	lfd	21, 232(4)
	lfd	22, 240(4)
	lfd	23, 248(4)
	lfd	24, 256(4)
	lfd	25, 264(4)
	lfd	26, 272(4)
	lfd	27, 280(4)
	lfd	28, 288(4)
	lfd	29, 296(4)
	lfd	30, 304(4)
	lfd	31, 312(4)
	ld	14, 32(4)
	ld	15, 40(4)
	ld	16, 48(4)
	ld	17, 56(4)
	ld	18, 64(4)
	ld	19, 72(4)
	ld	20, 80(4)
	ld	21, 88(4)
	ld	22, 96(4)
	ld	23, 104(4)
	ld	24, 112(4)
	ld	25, 120(4)
	ld	26, 128(4)
	ld	27, 136(4)
	ld	28, 144(4)
	ld	29, 152(4)
	ld	30, 160(4)
	ld	31, 168(4)
	ld	2, 24(4)
	ld	0, 16(4)
	mtcrf	255, 0
	ld	0, 8(4)
	ld	1, 0(4)
	mtlr	0
	blr
	.size	fiber_swap, .-fiber_swap

/* Primeira entrada de uma fibra: r14 = argumento, r15 = funcao (carregados por fiber_swap). */
	.globl	fiber_start
	.type	fiber_start, @function
fiber_start:
	mr	3, 14
	mtctr	15
	bctrl
	trap
	.size	fiber_start, .-fiber_start
