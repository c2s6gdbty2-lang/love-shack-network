/* SPDX-FileCopyrightText: 2026-2027 The Love Shack Network contributors
 * SPDX-License-Identifier: MIT */
#include <string.h>
#include "pakket.h"
static unsigned long t[4][256];
static void tabel(void) { unsigned long k; int i, j; for (i = 0; i < 256; i++) { k = (unsigned long)i; for (j = 0; j < 8; j++) k = k & 1 ? (k >> 1) ^ 0xEDB88320UL : k >> 1; t[0][i] = k; }
  for (i = 0; i < 256; i++) { k = t[0][i]; for (j = 1; j < 4; j++) { k = t[0][k & 255] ^ (k >> 8); t[j][i] = k; } } }
/* vier bytes per stap: het beeld van 1,6 MB wordt bij elke start gecontroleerd */
unsigned long crc32_deel(unsigned long c, const unsigned char *p, long n) {
  if (!t[0][1]) tabel(); c = ~c & 0xFFFFFFFFUL;
  for (; n >= 4; n -= 4, p += 4) c = t[3][(c & 255) ^ p[0]] ^ t[2][((c >> 8) & 255) ^ p[1]] ^ t[1][((c >> 16) & 255) ^ p[2]] ^ t[0][((c >> 24) & 255) ^ p[3]];
  while (n-- > 0) c = t[0][(c ^ *p++) & 255] ^ (c >> 8); return ~c & 0xFFFFFFFFUL; }
static int woord(const char **p, char *u, int max) { int n = 0; while (**p == ' ') (*p)++; while (**p && **p != ' ' && **p != '\n' && **p != '\r') { if (n >= max - 1) return 0; u[n++] = *(*p)++; } u[n] = 0; return n > 0; }
static int naamok(const char *s) { for (; *s; s++) if (!((*s >= 'A' && *s <= 'Z') || (*s >= 'a' && *s <= 'z') || (*s >= '0' && *s <= '9') || *s == '-' || *s == '.')) return 0; return 1; }
static int getal(const char **p, int basis, unsigned long *v) { char w[16]; const char *s = w; unsigned long r = 0; int c; if (!woord(p, w, sizeof w)) return 0;
  for (; *s; s++) { c = *s >= '0' && *s <= '9' ? *s - '0' : *s >= 'a' && *s <= 'f' ? *s - 'a' + 10 : 99; if (c >= basis) return 0; r = (r * (unsigned long)basis + (unsigned long)c) & 0xFFFFFFFFUL; } *v = r; return 1; }
int pak_lees(const char *p, struct Pakket *k) {
  int r = 0, eind = 0; char w[32]; unsigned long v; memset(k, 0, sizeof *k);
  while (*p) { r++;
    if (*p != '\n') { if (eind || !woord(&p, w, sizeof w)) return r;
      if (!strcmp(w, "LSNTHEME")) { if (r != 1 || !getal(&p, 10, &v) || v != 1) return r; }
      else if (r == 1) return r;
      else if (!strcmp(w, "KICK")) { if (!getal(&p, 10, &v)) return r; k->kick = (int)v; }
      else if (!strcmp(w, "MODE")) { if (!getal(&p, 16, &k->mode)) return r; }
      else if (!strcmp(w, "ITEM")) { struct Item *i = &k->i[k->n]; if (k->n >= ITEMS) return r;
        if (!woord(&p, i->thema, sizeof i->thema) || !naamok(i->thema) || !woord(&p, i->bestand, sizeof i->bestand) || !naamok(i->bestand)) return r;
        if (!woord(&p, w, sizeof w)) return r; if (!strcmp(w, "center")) i->plaats = 1; else if (strcmp(w, "tile")) return r;
        if (!woord(&p, w, sizeof w)) return r; if (!strcmp(w, "fast")) i->fast = 1; else if (strcmp(w, "chip")) return r;
        if (!getal(&p, 10, &i->min) || !getal(&p, 10, &i->maat) || !getal(&p, 16, &i->crc)) return r; k->n++; }
      else if (!strcmp(w, "END")) eind = 1;
      else return r;
      while (*p == ' ' || *p == '\r') p++; if (*p && *p != '\n') return r; }
    if (*p) p++; }
  return eind && k->n && k->kick ? 0 : r + 1;
}
int pak_compleet(const char *c, const char *m, long n) { unsigned long v; const char *p = c; return getal(&p, 16, &v) && (*p == '\n' || !*p) && p - c == 8 && v == crc32_deel(0, (const unsigned char *)m, n); }
static unsigned char *l4(unsigned char *u, unsigned long v) { u[0] = (unsigned char)(v >> 24); u[1] = (unsigned char)(v >> 16); u[2] = (unsigned char)(v >> 8); u[3] = (unsigned char)v; return u + 4; }
long prefs_maak(unsigned char *u, long max, const char *pad, int midden) {
  long n = (long)strlen(pad), tot; int w; unsigned char *b = u, *q; if (max < 200 + n) return 0; memset(u, 0, (size_t)max);
  memcpy(u, "FORM\0\0\0\0PREFPRHD", 16); u = l4(u + 16, 6) + 6;
  for (w = 0; w < 3; w++) { long d = w == 0 ? n : 0; memcpy(u, "PTRN", 4); q = l4(u + 4, 24 + d); q[17] = (unsigned char)w; if (w == 0 && midden) q[18] = 0x10; q[22] = (unsigned char)(d >> 8); q[23] = (unsigned char)d; memcpy(q + 24, pad, (size_t)d); u = q + 24 + d + (d & 1); }
  tot = (long)(u - b); l4(b + 4, (unsigned long)(tot - 8)); return tot;
}
