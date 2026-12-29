/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Erik Vermeer - Love Shack Network */
/* lsnadf.h - opdrachten van lsnadf.device (naast die van trackdisk.device). MIT. */
#ifndef LSNADF_H
#define LSNADF_H
#define LSNADF_NAME "lsnadf.device"
#define LSNADF_UNITS 4
#define LAC_INSERT 0x4C01   /* io_Data = struct LAInsert * */
#define LAC_EJECT  0x4C02
#define LAC_STATUS 0x4C03   /* io_Data = struct LAStatus * */
#define LAF_WRITE  1        /* schrijven toestaan (alleen voor een werkkopie) */
#define LAF_RAM    2        /* hele image in het geheugen */
struct LAInsert { BPTR la_File; ULONG la_Flags; STRPTR la_Name; };
struct LAStatus { ULONG ls_Present, ls_Flags, ls_Size, ls_Changes; char ls_Name[512]; };
#endif
