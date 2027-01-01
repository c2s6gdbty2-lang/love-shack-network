/* SPDX-FileCopyrightText: 2026-2027 The Love Shack Network contributors
 * SPDX-License-Identifier: MIT */
/* kalender.h - LSN Adaptive Desktop: zuivere kalenderlogica, zonder AmigaOS-afhankelijkheden (C89). */
#ifndef LSN_KALENDER_H
#define LSN_KALENDER_H
#define KAL_MAX 32
#define KAL_NAAM 16
struct KalRegel { int van, tot; char thema[KAL_NAAM]; };          /* MMDD; van > tot loopt over de jaarwisseling */
struct Kalender { int n; struct KalRegel r[KAL_MAX]; char rest[KAL_NAAM]; };
int kal_geldig(long jaar, int maand, int dag);                    /* 1 = bestaande datum in 2026..2099 */
int kal_uit_dagen(long dagen, long *jaar, int *maand, int *dag);  /* AmigaDOS ds_Days sinds 1-1-1978 */
int kal_lees(const char *tekst, struct Kalender *k);              /* 0 = goed, anders regelnummer van de fout */
const char *kal_kies(const struct Kalender *k, long dagen, const char *laatste); /* ongeldige datum: laatste, anders rest */
#endif
