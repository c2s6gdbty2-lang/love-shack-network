/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Erik Vermeer - Love Shack Network */
/* amidisk.h - gedeeld door de onderdelen van AmiDisk */
#ifndef AMIDISK_H
#define AMIDISK_H
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#include <dos/filehandler.h>
#include <devices/trackdisk.h>
#include <intuition/intuition.h>
#include <workbench/startup.h>
#include <workbench/workbench.h>
#include <workbench/icon.h>
#include <libraries/gadtools.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/gadtools.h>
#include <proto/graphics.h>
#include <proto/wb.h>
#include <proto/icon.h>
#include <proto/expansion.h>
#include <graphics/gfxbase.h>
/* amiga.lib niet gebruiken: die heeft een sprintf met 16-bits %d */
#define NewList(l) do { struct List *l_ = (struct List *)(l); l_->lh_Head = (struct Node *)&l_->lh_Tail; l_->lh_Tail = NULL; l_->lh_TailPred = (struct Node *)&l_->lh_Head; } while (0)
#ifndef ADNF_STARTPROC
#define ADNF_STARTPROC 1
#endif
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#define VERSIE "1.0.3"
#define DATUM "30.12.2026"
#define MAXPAD 512
#define ND 4
extern int engels;
#define T(nl, en) (engels ? (en) : (nl))
/* ---- backends ---- */
enum { B_GEEN, B_TRACKFILE, B_LSNADF };
struct Drive { char dev[8]; int unit, er, schrijf; char image[MAXPAD]; char volume[32]; int tijdelijk; };
struct Info { ULONG grootte; int dos, boot, eigenboot, ffs; char volume[32]; };
extern struct Drive drv[ND]; extern int backend; extern char fout[200];
int  be_start(void); void be_stop(void); void be_kijk(void);
int  be_erin(int d, const char *pad, int schrijf, int ram); int be_eruit(int d, int forceer);
int  vrije_drive(void); int wacht_volume(int d, int tiende); const char *be_naam(void);
int  bekijk(const char *pad, struct Info *i);
BPTR open_lang(const char *pad); BPTR lock_lang(const char *pad); int bestaat(const char *pad); int kopieer(const char *a, const char *b);
int  start_wb(const char *pad); int is_v44(void);
int  boot_ram(const char *pad); int naar_diskette(const char *pad, int unit, void (*voortgang)(int)); int uae_disk(const char *pad); int uae_map(char *vol, char *host); int wb_lopend(void);
int  uae_aanwezig(void); int in_gebruik(int d);
int  volgende_disk(const char *pad, int stap, char *uit);
void zet_fout(const char *f, ...);
#endif
