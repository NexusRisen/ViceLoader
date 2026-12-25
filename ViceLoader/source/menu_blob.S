/* The Vice Custom Mod menu image (ViceMenu.elf) embedded verbatim in .rodata. */
	.section .rodata
	.balign 16
	.globl menu_elf_start
menu_elf_start:
	.incbin MENU_ELF
	.globl menu_elf_end
menu_elf_end:
