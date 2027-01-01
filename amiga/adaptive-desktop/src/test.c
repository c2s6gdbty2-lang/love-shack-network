/* SPDX-FileCopyrightText: 2026-2027 The Love Shack Network contributors
 * SPDX-License-Identifier: MIT */
#include <stdio.h>
#include <string.h>
#include "pakket.h"
static int g, f; static void t(int o, const char *w) { if (o) g++; else { f++; printf("FOUT %s\n", w); } }
int main(int c, char **v) { struct Pakket p; char b[300], x[30]; unsigned char u[400]; long n; size_t i; const char *ok = "LSNTHEME 1\nKICK 47\nMODE 00029004\nITEM Classic Classic.iff tile chip 1000 10 cbf43926\nEND\n";
  t(crc32_deel(0, (const unsigned char *)"123456789", 9) == 0xCBF43926UL, "crc"); t(crc32_deel(crc32_deel(0, (const unsigned char *)"1234", 4), (const unsigned char *)"56789", 5) == 0xCBF43926UL, "crc in delen");
  t(pak_lees(ok, &p) == 0 && p.n == 1 && p.mode == 0x29004 && p.i[0].crc == 0xCBF43926UL, "manifest"); sprintf(x, "%08lx\n", crc32_deel(0, (const unsigned char *)ok, (long)strlen(ok))); t(pak_compleet(x, ok, (long)strlen(ok)), "compleet");
  for (i = 0; i < strlen(ok) - 1; i++) { memcpy(b, ok, i); b[i] = 0; t(pak_lees(b, &p) != 0 || i == strlen(ok) - 1, "afgekapt manifest"); t(!pak_compleet(x, b, (long)i), "afgekapt past niet"); }
  for (i = 0; i < strlen(ok); i++) { strcpy(b, ok); b[i] ^= 1; t(!pak_compleet(x, b, (long)strlen(ok)), "gewijzigd manifest"); }
  for (i = 0; i < 8; i++) { x[i] = 0; t(!pak_compleet(x, ok, (long)strlen(ok)), "afgekapt Complete"); sprintf(x, "%08lx\n", crc32_deel(0, (const unsigned char *)ok, (long)strlen(ok))); }
  t(pak_lees("LSNTHEME 1\nKICK 47\nITEM A ../x tile chip 1 1 0\nEND\n", &p) != 0 && pak_lees("LSNTHEME 1\nKICK 47\nITEM A SYS:x tile chip 1 1 0\nEND\n", &p) != 0, "pad geweigerd");
  n = prefs_maak(u, sizeof u, c > 1 ? v[1] : "SYS:LSN/x.iff", c > 2); if (c > 3) { FILE *h = fopen(v[3], "wb"); fwrite(u, 1, (size_t)n, h); fclose(h); } t(n > 0 && !(n & 1), "prefs");
  printf("%d passed, %d failed\n", g, f); return f != 0; }
