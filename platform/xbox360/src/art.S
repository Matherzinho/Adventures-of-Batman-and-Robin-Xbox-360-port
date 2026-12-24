/* As artes do menu (tools/gen_art.py) dentro do programa. */
	.section .rodata
	.balign 128
	.globl art_ui_px
art_ui_px:
	.incbin "art_ui.bin"
	.balign 128
	.globl art_bg_px
art_bg_px:
	.incbin "art_bg.bin"
	.section .note.GNU-stack,"",@progbits
