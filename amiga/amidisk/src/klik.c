/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Erik Vermeer - Love Shack Network */
/* AmiDisk-Klik 1.0 - ADF-bestanden met een dubbelklik openen op Workbench 2.x/3.1. Love Shack Network, MIT.
 * Workbench opent een bestand zonder .info altijd via "Execute a File". Dit programma laat alleen de taak Workbench, en alleen voor namen op
 * .adf, een virtueel icoon zien: bij het lezen van een map (ExNext) volgt na naam.adf ook naam.adf.info, en GetIcon() krijgt daarvoor het
 * icoon ENV:AmiDisk/adf.info. Op schijf wordt niets gemaakt of gewijzigd. Een echt icoon gaat altijd voor.
 * Start vanuit WBStartup; een tweede keer starten (of Ctrl-C) zet het uit. */
#include <exec/types.h>
#include <exec/ports.h>
#include <dos/dosextens.h>
#include <workbench/startup.h>
#define __NOLIBBASE__
#include <proto/exec.h>
#include <proto/dos.h>
#define SysBase (*(struct ExecBase **)4L)
struct DosLibrary *DOSBase; struct Library *IconBase; APTR o_nx, o_gi; static struct Task *wb;
static struct FileInfoBlock *open_fib; static struct FileInfoBlock echt; static int stand; static char naam[116];    /* 1 = virtueel icoon volgt, 2 = echte fib terugzetten */
extern const char klik_versie[]; asm("\t.text\n\t.globl _start\n_start:\tjra _begin\n\t.globl _klik_versie\n_klik_versie:\t.asciz \"$VER: AmiDisk-Klik 1.0 (29.12.2026) Love Shack Network\"\n\t.even\n");
static int len(const char *n) { int l = 0; while (n[l]) l++; return l; }
static int adf(const char *n) { int l = len(n); return l > 4 && l < 102 && n[l - 4] == '.' && (n[l - 3] | 32) == 'a' && (n[l - 2] | 32) == 'd' && (n[l - 1] | 32) == 'f'; }
static int is_wb(void) { struct Task *t = FindTask(NULL); const char *n, *w = "Workbench"; if (t == wb) return 1; if (!(n = t->tc_Node.ln_Name)) return 0; while (*w && *n == *w) { n++; w++; } if (*w || *n) return 0; wb = t; return 1; }
static void met_info(const char *n) { int i, l = len(n); static const char e[] = ".info"; for (i = 0; i < l; i++) naam[i] = n[i]; for (i = 0; i < 6; i++) naam[l + i] = e[i]; }
static int heeft_info(BPTR map, const char *n) { BPTR oud = map ? CurrentDir(map) : 0, l; met_info(n); l = Lock(naam, ACCESS_READ); if (l) UnLock(l); if (map) CurrentDir(oud); return l != 0; }
/* voor ExNext: 1 = afgehandeld, 0 = gewoon doorgaan */
LONG voor_nx(BPTR l, struct FileInfoBlock *f) {
  int i; if (!stand || f != open_fib || !is_wb()) return 0;
  if (stand == 2) { CopyMem(&echt, f, sizeof echt); stand = 0; return 0; }
  CopyMem(f, &echt, sizeof echt); stand = 2; met_info(echt.fib_FileName); for (i = 0; (f->fib_FileName[i] = naam[i]); i++) ; f->fib_Size = 1200; f->fib_NumBlocks = 3; f->fib_Protection = 0; return 1;
}
void na_nx(LONG ok, BPTR l, struct FileInfoBlock *f) { if (!is_wb()) return; if (ok && f->fib_DirEntryType < 0 && adf(f->fib_FileName) && !heeft_info(l, f->fib_FileName)) { open_fib = f; stand = 1; } else if (f == open_fib) stand = 0; }
const char *welk(const char *n) { return n && is_wb() && adf(n) && !heeft_info(0, n) ? "ENV:AmiDisk/adf" : n; }
asm("\t.globl _p_nx\n_p_nx:\n\tmovem.l d1-d2,-(sp)\n\tmovem.l d1-d2/a6,-(sp)\n\tmove.l d2,-(sp)\n\tmove.l d1,-(sp)\n\tjsr _voor_nx\n\taddq.l #8,sp\n\tmovem.l (sp)+,d1-d2/a6\n\ttst.l d0\n\tjne 1f\n\tmove.l _o_nx,a0\n\tjsr (a0)\n"
    "\tmove.l d0,-(sp)\n\tmove.l 8(sp),-(sp)\n\tmove.l 8(sp),-(sp)\n\tmove.l d0,-(sp)\n\tjsr _na_nx\n\tlea 12(sp),sp\n\tmove.l (sp)+,d0\n1:\taddq.l #8,sp\n\tmove.l d0,d1\n\trts\n"); void p_nx(void);
asm("\t.globl _p_gi\n_p_gi:\n\tmovem.l a1-a2/a6,-(sp)\n\tmove.l a0,-(sp)\n\tjsr _welk\n\taddq.l #4,sp\n\tmovem.l (sp)+,a1-a2/a6\n\tmove.l d0,a0\n\tmove.l _o_gi,-(sp)\n\trts\n"); void p_gi(void);
#define LNX -108
#define LGI -42
LONG begin(void) {
  struct Process *me = (struct Process *)FindTask(NULL); struct Message *w = NULL; struct MsgPort *mp, *a;
  if (!me->pr_CLI) { WaitPort(&me->pr_MsgPort); w = GetMsg(&me->pr_MsgPort); }
  DOSBase = (struct DosLibrary *)OpenLibrary("dos.library", 37); IconBase = OpenLibrary("icon.library", 37);
  if (DOSBase && IconBase && IconBase->lib_Version < 44) {
    Forbid(); if ((a = FindPort("AMIDISK-KLIK"))) { Signal(a->mp_SigTask, SIGBREAKF_CTRL_C); Permit(); }
    else if ((mp = CreateMsgPort())) { mp->mp_Node.ln_Name = "AMIDISK-KLIK"; AddPort(mp);
      o_nx = SetFunction((struct Library *)DOSBase, LNX, (APTR)p_nx); o_gi = SetFunction(IconBase, LGI, (APTR)p_gi); Permit();
      for (;;) { APTR x, y; Wait(SIGBREAKF_CTRL_C); Forbid();       /* alleen weg als niemand na ons heeft gepatcht */
        x = SetFunction((struct Library *)DOSBase, LNX, o_nx); y = SetFunction(IconBase, LGI, o_gi); if (x == (APTR)p_nx && y == (APTR)p_gi) { Permit(); break; }
        SetFunction((struct Library *)DOSBase, LNX, x); SetFunction(IconBase, LGI, y); Permit(); }
      RemPort(mp); DeleteMsgPort(mp); Delay(100); }
    else Permit(); }
  if (IconBase) CloseLibrary(IconBase); if (DOSBase) CloseLibrary((struct Library *)DOSBase); if (w) { Forbid(); ReplyMsg(w); } return 0;
}
