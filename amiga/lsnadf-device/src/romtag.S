| SPDX-License-Identifier: MIT
| Copyright (c) 2026 Erik Vermeer - Love Shack Network
| romtag.S - kop van lsnadf.device
	.text
	.globl _romtag
	moveq #-1,d0
	rts
_romtag:
	.word 0x4afc
	.long _romtag
	.long _eind
	.byte 0x80,37,3,0
	.long _devnaam
	.long _devid
	.long _inittab
_inittab:
	.long 64		| sizeof(struct LABase), bewaakt in lsnadf.c
	.long _functab
	.long 0
	.long _DevInit
_functab:
	.long _DevOpen,_DevClose,_DevExpunge,_DevNull,_DevBeginIO,_DevAbortIO,-1
	.globl _devnaam
_devnaam: .asciz "lsnadf.device"
	.globl _devid
_devid: .asciz "lsnadf.device 1.0 (29.12.2026) LSN AmiDisk\r\n"
	.even
