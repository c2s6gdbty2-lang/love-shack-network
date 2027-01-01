/* SPDX-FileCopyrightText: 2026-2027 The Love Shack Network contributors
 * SPDX-License-Identifier: MIT */
/* pakket.h - themapakket lezen en kiezen; zonder AmigaOS-aanroepen, los te testen (C89). */
#ifndef LSN_PAKKET_H
#define LSN_PAKKET_H
#define ITEMS 40
struct Item { char thema[16], bestand[32]; int plaats; int fast; unsigned long min, maat, crc; };  /* plaats: 0 tegel, 1 midden */
struct Pakket { int kick; unsigned long mode; int n; struct Item i[ITEMS]; };
unsigned long crc32_deel(unsigned long c, const unsigned char *p, long n);        /* start met 0 */
int pak_lees(const char *tekst, struct Pakket *p);                                /* 0 = goed, anders regelnummer */
int pak_compleet(const char *complete, const char *manifest, long n);             /* 'Complete' hoort bij dit Manifest */
long prefs_maak(unsigned char *u, long max, const char *pad, int midden);         /* wbpattern.prefs, een verwijzing */
#endif
