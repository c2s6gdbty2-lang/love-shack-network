/* SPDX-FileCopyrightText: 2026-2027 The Love Shack Network contributors
 * SPDX-License-Identifier: MIT */
/* LSNTheme - LSN Adaptive Desktop. Kiest bij het opstarten de backdrop op datum.
 * Schrijft bij BOOT uitsluitend in ENV: (RAM), nooit in ENVARC:, en blijft niet in het geheugen. */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <intuition/intuition.h>
#include <workbench/startup.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <stdio.h>
#include <string.h>
#include "kalender.h"
#include "pakket.h"
static const char versie[] = "$VER: LSNTheme 1.0 (1.1.2027) beta 1, Love Shack Network";
#define MAP "SYS:LSN/Theme"
#define MODUS MAP "/Prefs/Mode"
#define PREFS "ENV:Sys/wbpattern.prefs"
static struct Pakket pak; static struct Kalender kal; static char dir[80], reden[100]; static LONG nepdag = -1, nepmem = -1;
static const char *themas[] = { "Classic", "Spring", "Summer", "Autumn", "Winter", "Christmas", "NewYear" };

static LONG lees(const char *f, char *u, LONG max) { BPTR h = Open((STRPTR)f, MODE_OLDFILE); LONG n; u[0] = 0; if (!h) return -1; n = Read(h, u, max - 1); Close(h); if (n < 0) return -1; u[n] = 0; return n; }
static int schrijf(const char *f, const void *d, LONG n) { BPTR h = Open((STRPTR)f, MODE_NEWFILE); LONG r; if (!h) return 0; r = Write(h, (APTR)d, n); return Close(h) && r == n; }
/* prefs via tijdelijk bestand zou een tweede melding aan IPrefs geven; ENV: is RAM, dus een directe schrijfactie is klein en snel */

static int laad(const char *map) { static char m[8000], c[2000], f[120]; LONG n;
  sprintf(f, "%s/Manifest", map); n = lees(f, m, sizeof m); if (n <= 0 || n >= (LONG)sizeof m - 1) return 0;
  sprintf(f, "%s/Complete", map); if (lees(f, c, sizeof c) <= 0 || !pak_compleet(c, m, n)) return 0;
  if (pak_lees(m, &pak)) return 0;
  sprintf(f, "%s/Calendar", map); if (lees(f, c, sizeof c) <= 0 || kal_lees(c, &kal)) { kal.n = 0; strcpy(kal.rest, "Classic"); strcpy(reden, "calendar cannot be used"); }
  return 1; }
/* hoogste versiemap V0001..V9999 met een kloppend Complete */
static int zoek(void) { struct FileInfoBlock *b = AllocDosObject(DOS_FIB, NULL); BPTR l; int best = 0, grens = 10000, v; char p[80];
  if (!b) return 0;
  for (;;) { best = 0; if (!(l = Lock((STRPTR)MAP "/Cache", ACCESS_READ))) break;
    if (Examine(l, b)) while (ExNext(l, b)) if (b->fib_DirEntryType > 0 && b->fib_FileName[0] == 'V' && strlen((char *)b->fib_FileName) == 5 && sscanf((char *)b->fib_FileName + 1, "%d", &v) == 1 && v > best && v < grens) best = v;
    UnLock(l); if (!best) break; sprintf(p, MAP "/Cache/V%04d", best); if (laad(p)) { strcpy(dir, p); break; } grens = best; strcpy(reden, "newest package is incomplete"); }
  FreeDosObject(DOS_FIB, b); return best; }
static int heel(const struct Item *i, const char *f) { BPTR h = Open((STRPTR)f, MODE_OLDFILE); static unsigned char *b; unsigned long c = 0, t = 0; LONG n = 0; int ok; if (!h) return 0;
  if (!(b = AllocVec(65536, MEMF_ANY))) { Close(h); return 0; } while ((n = Read(h, b, 65536)) > 0) { c = crc32_deel(c, b, n); t += (unsigned long)n; } ok = n == 0 && t == i->maat && c == i->crc; FreeVec(b); Close(h); return ok; }
/* scherm uit ENV:Sys/screenmode.prefs; het pakket geldt alleen voor die weergave */
static ULONG mode(void) { static char b[300]; LONG n = lees("ENV:Sys/screenmode.prefs", b, sizeof b), i; const unsigned char *u = (unsigned char *)b; for (i = 0; i + 28 <= n; i++) if (!memcmp(b + i, "SCRM", 4)) { u += i + 24; return ((ULONG)u[0] << 24) | ((ULONG)u[1] << 16) | ((ULONG)u[2] << 8) | u[3]; } return 0; }
/* minima gelden voor LoadWB; draait Workbench al, dan zijn scherm en huidige backdrop al betaald (gemeten: circa 900 kB) */
static LONG nodig(const struct Item *x) { LONG m = (LONG)x->min; if (!x->fast && nepmem < 0 && FindTask((STRPTR)"Workbench")) m = m > 900000 ? m - 900000 : 0; return m; }
static LONG vrij(int fast) { return nepmem >= 0 ? nepmem : (LONG)AvailMem((fast ? MEMF_FAST : MEMF_CHIP) | MEMF_LARGEST); }

static int zet(const char *thema, char *wat) { char f[120]; static unsigned char p[400]; static char oud[400]; int i; LONG n;
  for (i = 0; i < pak.n; i++) { const struct Item *x = &pak.i[i]; if (strcmp(x->thema, thema)) continue;
    if (nepmem < 0 && FindTask((STRPTR)"Workbench")) { int w; for (w = 0; w < 20 && vrij(x->fast) < nodig(x); w++) Delay(25); }   /* alleen bij wisselen in een lopende sessie: vorige beeld kan nog laden */
    if (vrij(x->fast) < nodig(x)) { strcpy(reden, "not enough memory for the first choice"); continue; }
    sprintf(f, "%s/%s", dir, x->bestand); if (!heel(x, f)) { sprintf(reden, "%s is missing or damaged", x->bestand); if (strcmp(thema, "Classic")) return 0; continue; }
    n = prefs_maak(p, sizeof p, f, x->plaats); if (!n) return 0; strcpy(wat, x->bestand);
    if (lees(PREFS, oud, sizeof oud) == n && !memcmp(oud, p, (size_t)n)) return 1;      /* al actief: niets schrijven */
    return schrijf(PREFS, p, n); }
  return 0; }
static void herstel(void) { static char b[2000]; LONG n = lees("ENVARC:Sys/wbpattern.prefs", b, sizeof b); if (n > 0) schrijf(PREFS, b, n); else DeleteFile((STRPTR)PREFS); }

static int pas_toe(void) { static char m[40], wat[40], s[500]; const char *t; struct DateStamp a, b; LONG chip, fast; int ok = 0; strcpy(wat, "original"); reden[0] = 0;
  DateStamp(&a); chip = (LONG)AvailMem(MEMF_CHIP | MEMF_LARGEST); fast = (LONG)AvailMem(MEMF_FAST | MEMF_LARGEST);
  if (lees(MODUS, m, sizeof m) < 0) strcpy(m, "auto"); m[strcspn(m, "\r\n")] = 0; t = "-";
  if (!strcmp(m, "off")) strcpy(reden, "switched off");
  else if (!zoek()) strcpy(reden, "no valid theme package");
  else if (SysBase->LibNode.lib_Version < 45 ? pak.kick >= 45 : pak.kick < 45) strcpy(reden, "package is for another Workbench");
  else if (pak.mode && mode() != pak.mode) strcpy(reden, "package is for another screen mode");
  else { LONG dag; struct DateStamp d; long j; int mm, dd; DateStamp(&d); dag = nepdag >= 0 ? nepdag : d.ds_Days;
    if (!strcmp(m, "auto")) { t = kal_kies(&kal, dag, "Classic"); if (!kal_uit_dagen(dag, &j, &mm, &dd)) strcpy(reden, "invalid date"); } else if (!strcmp(m, "classic")) t = "Classic"; else t = m;
    ok = zet(t, wat); if (!ok && strcmp(t, "Classic")) { t = "Classic"; ok = zet(t, wat); } }
  if (!ok) { herstel(); t = "-"; strcpy(wat, "original"); }
  DateStamp(&b); sprintf(s, "%s\nmode=%s\ntheme=%s\nfile=%s\npackage=%s\nreason=%s\nchip_largest=%ld\nfast_largest=%ld\ntime_ms=%ld\n", versie + 6, m, t, wat, dir[0] ? dir : "-", reden[0] ? reden : "-", (long)chip, (long)fast, (long)((b.ds_Minute - a.ds_Minute) * 3000 + b.ds_Tick - a.ds_Tick) * 20);
  schrijf("ENV:LSNTheme.status", s, (LONG)strlen(s)); return ok || !strcmp(m, "off"); }
static int modus(const char *w) { char b[40]; int i, ok = !strcmp(w, "auto") || !strcmp(w, "classic") || !strcmp(w, "off"); for (i = 0; i < 7; i++) ok |= !strcmp(w, themas[i]); if (!ok) return 0; sprintf(b, "%s\n", w); return schrijf(MODUS, b, (LONG)strlen(b)) && pas_toe(); }
static LONG vraag(const char *t, const char *g) { struct EasyStruct e = { sizeof(struct EasyStruct), 0, (STRPTR)"LSN Adaptive Desktop", NULL, NULL }; e.es_TextFormat = (STRPTR)t; e.es_GadgetFormat = (STRPTR)g; return EasyRequestArgs(NULL, &e, NULL, NULL); }
static void venster(void) { static char s[700], m[600]; for (;;) { LONG k; if (lees("ENV:LSNTheme.status", s, sizeof s) < 0) strcpy(s, "(not started yet)"); sprintf(m, "%s\nChoose a setting:", s);
    k = vraag(m, "Automatic|Classic|Theme...|Refresh|Original|Close");
    if (k == 0) return; if (k == 1) modus("auto"); else if (k == 2) modus("classic"); else if (k == 4) pas_toe(); else if (k == 5) modus("off");
    else { k = vraag("Which theme do you want to keep?", "Spring|Summer|Autumn|Winter|Christmas|NewYear|Back"); if (k > 0) modus(themas[k]); } Delay(25); } }
int main(int argc, char **argv) { struct Process *ik = (struct Process *)FindTask(NULL); APTR oud = ik->pr_WindowPtr; int r = 0;
  if (argc == 0) { venster(); return 0; }
  { LONG a[7]; struct RDArgs *q; memset(a, 0, sizeof a); q = ReadArgs((STRPTR)"BOOT/S,MODE/K,STATUS/S,RESTORE/S,WINDOW/S,DAY/K/N,MEM/K/N", a, NULL); if (!q) { PrintFault(IoErr(), (STRPTR)"LSNTheme"); return 20; }
    if (a[5]) nepdag = *(LONG *)a[5]; if (a[6]) nepmem = *(LONG *)a[6];
    ik->pr_WindowPtr = (APTR)-1;                                  /* nooit een systeemvenster tijdens het opstarten */
    if (a[4]) { ik->pr_WindowPtr = oud; venster(); } else if (a[3]) r = modus("off") ? 0 : 10; else if (a[1]) r = modus((char *)a[1]) ? 0 : 10; else if (a[0]) r = pas_toe() ? 0 : 5;
    if (a[2]) { static char s[500]; if (lees("ENV:LSNTheme.status", s, sizeof s) >= 0) PutStr((STRPTR)s); else r = 5; }
    ik->pr_WindowPtr = oud; FreeArgs(q); }
  return r; }
