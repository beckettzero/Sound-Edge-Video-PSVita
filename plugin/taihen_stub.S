/* taiGetModuleExportFunc por NID (taihen 0x203D1A28, funcion 0x6231AAD1) */
	.arm
	.section .vitalink.fstubs.taihen,"ax",%progbits
	.align 4
	.global fuExportFunc
	.type fuExportFunc, %function
fuExportFunc:
	.word 0x00000000
	.word 0x203D1A28
	.word 0x6231AAD1
	.inst 0xE320F000
	.size fuExportFunc, 16
	.section .note.GNU-stack,"",%progbits
