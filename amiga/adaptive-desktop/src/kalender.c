/* SPDX-FileCopyrightText: 2026-2027 The Love Shack Network contributors
 * SPDX-License-Identifier: MIT */
#include "kalender.h"
static int schrikkel(long j) { return (j % 4 == 0 && j % 100 != 0) || j % 400 == 0; }
static int mdagen(long j, int m) { static const char d[12] = {31,28,31,30,31,30,31,31,30,31,30,31}; return m == 2 && schrikkel(j) ? 29 : d[m - 1]; }
int kal_geldig(long j, int m, int d) { return j >= 2026 && j <= 2099 && m >= 1 && m <= 12 && d >= 1 && d <= mdagen(j, m); }
int kal_uit_dagen(long n, long *j, int *m, int *d) {
  long y = 1978; int k = 1; if (n < 0 || n > 60000L) return 0;
  while (n >= (schrikkel(y) ? 366 : 365)) { n -= schrikkel(y) ? 366 : 365; y++; }
  while (n >= mdagen(y, k)) { n -= mdagen(y, k); k++; }
  *j = y; *m = k; *d = (int)n + 1; return kal_geldig(y, k, *d);
}
static int mmdd(const char **p) { int i, v = 0; for (i = 0; i < 4; i++, (*p)++) { if (**p < '0' || **p > '9') return -1; v = v * 10 + (**p - '0'); }
  return v / 100 >= 1 && v / 100 <= 12 && v % 100 >= 1 && v % 100 <= mdagen(2028, v / 100) ? v : -1; }
static void wit(const char **p) { while (**p == ' ' || **p == '\t' || **p == '\r') (*p)++; }
static int naam(const char **p, char *u) { int i = 0; while ((**p >= 'A' && **p <= 'Z') || (**p >= 'a' && **p <= 'z') || (**p >= '0' && **p <= '9')) { if (i >= KAL_NAAM - 1) return 0; u[i++] = *(*p)++; } u[i] = 0; return i > 0; }
int kal_lees(const char *p, struct Kalender *k) {
  int regel = 0; k->n = 0; k->rest[0] = 0;
  while (*p) {
    regel++; wit(&p);
    if (*p != ';' && *p != '\n' && *p) {
      if (*p == '*') { p++; wit(&p); if (k->rest[0] || !naam(&p, k->rest)) return regel; }
      else { struct KalRegel *r; if (k->rest[0] || k->n >= KAL_MAX) return regel; r = &k->r[k->n];
        if ((r->van = mmdd(&p)) < 0) return regel; if (*p != ' ' && *p != '\t') return regel; wit(&p); if ((r->tot = mmdd(&p)) < 0) return regel; if (*p != ' ' && *p != '\t') return regel; wit(&p); if (!naam(&p, r->thema)) return regel; k->n++; }
      wit(&p); if (*p && *p != '\n') return regel;
    } else while (*p && *p != '\n') p++;
    if (*p) p++;
  }
  return k->rest[0] ? 0 : regel + 1;                              /* de vangnetregel is verplicht */
}
const char *kal_kies(const struct Kalender *k, long dagen, const char *laatste) {
  long j; int m, d, v, i; if (!kal_uit_dagen(dagen, &j, &m, &d)) return laatste && *laatste ? laatste : k->rest;
  v = m * 100 + d; for (i = 0; i < k->n; i++) { const struct KalRegel *r = &k->r[i]; if (r->van <= r->tot ? v >= r->van && v <= r->tot : v >= r->van || v <= r->tot) return r->thema; }
  return k->rest;
}
