/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Erik Vermeer - Love Shack Network */
/* lsnadf.device 1.0 - virtuele diskettedrive voor ADF-images, Kickstart 2.04+ en 68000+.
 * Bestaat omdat geen enkele vrij te verspreiden driver voor Kickstart 2.04-3.1 op een 68000 zowel schrijfbeveiliging
 * als schijfwissels (TD_ADDCHANGEINT) biedt. Op AmigaOS 3.2 gebruikt AmiDisk trackfile.device van het systeem.
 * Love Shack Network, eigen werk, MIT-licentie. */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/devices.h>
#include <exec/errors.h>
#include <exec/interrupts.h>
#include <exec/execbase.h>
#include <devices/trackdisk.h>
#include <dos/dosextens.h>
#include <dos/dostags.h>
#define __NOLIBBASE__
#include <proto/exec.h>
#include <proto/dos.h>
#include "lsnadf.h"
#define TRK 5632
#define NTRK 4
#define R(r) __asm(#r)
#define MU(a, b) ((ULONG)(UWORD)(a) * (UWORD)(b))   /* alleen 16-bits rekenwerk: geen libgcc nodig op de 68000 */
struct LAUnit { struct Unit u; struct LABase *base; ULONG nr; struct Process *proc; struct MinList ints; struct Interrupt *oudint;
  BPTR fh; UBYTE *ram; ULONG size, flags, changes, present; LONG trk[NTRK]; ULONG oud[NTRK], klok; UBYTE *buf; char naam[512]; };
struct LABase { struct Device dev; BPTR seg; struct ExecBase *sys; struct DosLibrary *dos; struct LAUnit *unit[LSNADF_UNITS]; };
typedef char grootte_klopt[sizeof(struct LABase) <= 64 ? 1 : -1];
#define SysBase (*(struct ExecBase **)4L)
#define DOSBase (b->dos)
extern const char devnaam[], devid[];

struct LABase *DevInit(register struct LABase *b R(d0), register BPTR seg R(a0), register struct ExecBase *sys R(a6)) {
  b->sys = sys; b->seg = seg; b->dev.dd_Library.lib_Node.ln_Type = NT_DEVICE; b->dev.dd_Library.lib_Node.ln_Name = (char *)devnaam;
  b->dev.dd_Library.lib_Flags = LIBF_SUMUSED | LIBF_CHANGED; b->dev.dd_Library.lib_Version = 1; b->dev.dd_Library.lib_Revision = 0; b->dev.dd_Library.lib_IdString = (APTR)devid;
  b->dos = (struct DosLibrary *)OpenLibrary("dos.library", 37);
  if (!b->dos) { FreeMem((UBYTE *)b - b->dev.dd_Library.lib_NegSize, b->dev.dd_Library.lib_NegSize + b->dev.dd_Library.lib_PosSize); return NULL; }
  return b;
}
static void leeg(struct LABase *b, struct LAUnit *u) {
  int i; if (u->fh) Close(u->fh); if (u->ram) FreeMem(u->ram, u->size);
  u->fh = 0; u->ram = NULL; u->present = 0; u->naam[0] = 0; for (i = 0; i < NTRK; i++) u->trk[i] = -1;
}
static void meld(struct LAUnit *u) {   /* schijfwissel doorgeven zoals trackdisk.device */
  struct Node *n; Forbid(); u->changes++;
  if (u->oudint) Cause(u->oudint);
  for (n = (struct Node *)u->ints.mlh_Head; n->ln_Succ; n = n->ln_Succ) Cause((struct Interrupt *)((struct IOStdReq *)n)->io_Data);
  Permit();
}
static void kopieer(const UBYTE *s, UBYTE *d, ULONG n) { CopyMem((APTR)s, d, n); }
static BYTE lees(struct LABase *b, struct LAUnit *u, UBYTE *d, ULONG o, ULONG n) {
  if (u->ram) { kopieer(u->ram + o, d, n); return 0; }
  while (n) { UWORD t = (UWORD)(o >> 9) / (UWORD)11; ULONG to = MU(t, TRK), in = o - to, k = TRK - in; int i, j = 0;
    if (k > n) k = n;
    for (i = 0; i < NTRK; i++) if (u->trk[i] == t) break;
    if (i == NTRK) { for (i = 0; i < NTRK; i++) if (u->oud[i] < u->oud[j]) j = i;
      i = j; u->trk[i] = -1;
      if (Seek(u->fh, to, OFFSET_BEGINNING) < 0 || Read(u->fh, u->buf + MU(i, TRK), TRK) != TRK) return TDERR_NoSecHdr;
      u->trk[i] = t; }
    u->oud[i] = ++u->klok; kopieer(u->buf + MU(i, TRK) + in, d, k); d += k; o += k; n -= k; }
  return 0;
}
static BYTE schrijf(struct LABase *b, struct LAUnit *u, UBYTE *s, ULONG o, ULONG n) {
  int i; if (!(u->flags & LAF_WRITE)) return TDERR_WriteProt;
  if (u->ram) { kopieer(s, u->ram + o, n); return 0; }
  for (i = 0; i < NTRK; i++) u->trk[i] = -1;
  if (Seek(u->fh, o, OFFSET_BEGINNING) < 0 || Write(u->fh, s, n) != n) return TDERR_NotSpecified;
  return 0;
}
static BYTE erin(struct LABase *b, struct LAUnit *u, struct LAInsert *in) {
  LONG g; int i; BPTR f = in->la_File;
  if (u->present) { leeg(b, u); meld(u); }
  if (Seek(f, 0, OFFSET_END) < 0 || (g = Seek(f, 0, OFFSET_BEGINNING)) < 0 || (g != 160L * TRK && g != 320L * TRK)) { Close(f); return IOERR_BADLENGTH; }
  u->size = g; u->flags = in->la_Flags; u->fh = f;
  if (u->flags & LAF_RAM) {
    if ((u->ram = AllocMem(g, MEMF_ANY))) { if (Read(f, u->ram, g) != g) { leeg(b, u); return TDERR_NotSpecified; } Close(f); u->fh = 0; }
    else u->flags &= ~LAF_RAM;            /* geen geheugen: gewoon vanaf het bestand */
  }
  for (i = 0; i < 511 && in->la_Name && in->la_Name[i]; i++) u->naam[i] = in->la_Name[i];
  u->naam[i] = 0; u->present = 1; meld(u); return 0;
}
static void NewList(struct List *l) { l->lh_Head = (struct Node *)&l->lh_Tail; l->lh_Tail = NULL; l->lh_TailPred = (struct Node *)&l->lh_Head; }
static struct LAUnit *nieuw;
static void werk(void) {
  struct LAUnit *u = nieuw; struct LABase *b = u->base; struct IOStdReq *io; int i;
  u->u.unit_MsgPort.mp_SigBit = AllocSignal(-1); u->u.unit_MsgPort.mp_SigTask = FindTask(NULL); u->u.unit_MsgPort.mp_Flags = PA_SIGNAL;
  for (i = 0; i < NTRK; i++) u->trk[i] = -1;
  Signal(u->proc->pr_Task.tc_UserData, SIGF_SINGLE);
  for (;;) { WaitPort(&u->u.unit_MsgPort);
    while ((io = (struct IOStdReq *)GetMsg(&u->u.unit_MsgPort))) { UWORD c = io->io_Command; if (c < 0x4C00) c &= ~TDF_EXTCOM; io->io_Error = 0;
      switch (c) {
        case CMD_READ: case CMD_WRITE: case TD_FORMAT:
          io->io_Actual = 0;
          if (!u->present) { io->io_Error = TDERR_DiskChanged; break; }
          if ((io->io_Command & TDF_EXTCOM) && ((struct IOExtTD *)io)->iotd_Count < u->changes) { io->io_Error = TDERR_DiskChanged; break; }
          if ((io->io_Offset | io->io_Length) & 511) { io->io_Error = IOERR_BADLENGTH; break; }
          if (io->io_Offset >= u->size || io->io_Length > u->size - io->io_Offset) { io->io_Error = IOERR_BADADDRESS; break; }
          io->io_Error = c == CMD_READ ? lees(b, u, io->io_Data, io->io_Offset, io->io_Length) : schrijf(b, u, io->io_Data, io->io_Offset, io->io_Length);
          if (!io->io_Error) io->io_Actual = io->io_Length;
          break;
        case LAC_INSERT: io->io_Error = erin(b, u, io->io_Data); break;
        case LAC_EJECT: if (u->present) { leeg(b, u); meld(u); } break;
      }
      ReplyMsg(&io->io_Message); } }
}
void DevOpen(register ULONG nr R(d0), register struct IOStdReq *io R(a1), register ULONG fl R(d1), register struct LABase *b R(a6)) {
  struct LAUnit *u; io->io_Error = IOERR_OPENFAIL; io->io_Device = NULL;
  if (nr >= LSNADF_UNITS) return;
  b->dev.dd_Library.lib_OpenCnt++;
  if (!(u = b->unit[nr])) { struct Process *p; struct Task *ik = FindTask(NULL);
    if (ik->tc_Node.ln_Type != NT_PROCESS || !(u = AllocMem(sizeof *u, MEMF_PUBLIC | MEMF_CLEAR))) goto fout;
    if (!(u->buf = AllocMem(NTRK * TRK, MEMF_PUBLIC))) { FreeMem(u, sizeof *u); goto fout; }
    u->base = b; u->nr = nr; u->u.unit_MsgPort.mp_Node.ln_Type = NT_MSGPORT; u->u.unit_MsgPort.mp_Flags = PA_IGNORE;
    NewList(&u->u.unit_MsgPort.mp_MsgList); NewList((struct List *)&u->ints);
    SetSignal(0, SIGF_SINGLE); Forbid(); nieuw = u;
    p = CreateNewProcTags(NP_Entry, (ULONG)werk, NP_Name, (ULONG)"lsnadf.device", NP_Priority, 4, NP_StackSize, 4096, NP_WindowPtr, -1, NP_CurrentDir, 0, NP_HomeDir, 0, NP_CopyVars, FALSE, NP_CloseInput, FALSE, NP_CloseOutput, FALSE, NP_Input, 0, NP_Output, 0, TAG_DONE);
    if (p) { u->proc = p; p->pr_Task.tc_UserData = ik; }
    if (!p) { Permit(); FreeMem(u->buf, NTRK * TRK); FreeMem(u, sizeof *u); goto fout; }
    Wait(SIGF_SINGLE); Permit(); b->unit[nr] = u; }
  u->u.unit_OpenCnt++; b->dev.dd_Library.lib_Flags &= ~LIBF_DELEXP;
  io->io_Device = &b->dev; io->io_Unit = &u->u; io->io_Error = 0; io->io_Message.mn_Node.ln_Type = NT_REPLYMSG; return;
fout: b->dev.dd_Library.lib_OpenCnt--;
}
BPTR DevClose(register struct IOStdReq *io R(a1), register struct LABase *b R(a6)) {
  ((struct LAUnit *)io->io_Unit)->u.unit_OpenCnt--; io->io_Unit = (APTR)-1; io->io_Device = (APTR)-1; b->dev.dd_Library.lib_OpenCnt--; return 0;
}
BPTR DevExpunge(register struct LABase *b R(a6)) {      /* alleen weg als er nooit een drive gestart is */
  int i; BPTR s = b->seg; for (i = 0; i < LSNADF_UNITS; i++) if (b->unit[i]) return 0;
  if (b->dev.dd_Library.lib_OpenCnt) { b->dev.dd_Library.lib_Flags |= LIBF_DELEXP; return 0; }
  Remove(&b->dev.dd_Library.lib_Node); CloseLibrary((struct Library *)b->dos);
  FreeMem((UBYTE *)b - b->dev.dd_Library.lib_NegSize, b->dev.dd_Library.lib_NegSize + b->dev.dd_Library.lib_PosSize); return s;
}
ULONG DevNull(void) { return 0; }
LONG DevAbortIO(register struct IOStdReq *io R(a1), register struct LABase *b R(a6)) {
  struct LAUnit *u = (struct LAUnit *)io->io_Unit; struct Node *n; LONG r = IOERR_NOCMD;
  Forbid(); for (n = u->u.unit_MsgPort.mp_MsgList.lh_Head; n->ln_Succ; n = n->ln_Succ) if (n == &io->io_Message.mn_Node) { Remove(n); io->io_Error = IOERR_ABORTED; ReplyMsg(&io->io_Message); r = 0; break; }
  Permit(); return r;
}
void DevBeginIO(register struct IOStdReq *io R(a1), register struct LABase *b R(a6)) {
  struct LAUnit *u = (struct LAUnit *)io->io_Unit; UWORD c = io->io_Command; if (c < 0x4C00) c &= ~TDF_EXTCOM;
  io->io_Message.mn_Node.ln_Type = NT_MESSAGE; io->io_Error = 0;
  switch (c) {
    case CMD_READ: case CMD_WRITE: case TD_FORMAT: case LAC_INSERT: case LAC_EJECT:
      io->io_Flags &= ~IOF_QUICK; PutMsg(&u->u.unit_MsgPort, &io->io_Message); return;
    case CMD_RESET: case CMD_UPDATE: case CMD_CLEAR: case CMD_STOP: case CMD_START: case CMD_FLUSH: case TD_SEEK: break;
    case TD_MOTOR: io->io_Actual = 0; break;
    case TD_CHANGENUM: io->io_Actual = u->changes; break;
    case TD_CHANGESTATE: io->io_Actual = u->present ? 0 : 1; break;
    case TD_PROTSTATUS: if (!u->present) io->io_Error = TDERR_DiskChanged; else io->io_Actual = (u->flags & LAF_WRITE) ? 0 : 1; break;
    case TD_GETDRIVETYPE: io->io_Actual = u->size == 320L * TRK ? DRIVE3_5_150RPM : DRIVE3_5; break;
    case TD_GETNUMTRACKS: io->io_Actual = 160; break;
    case TD_REMOVE: u->oudint = io->io_Data; break;
    case TD_ADDCHANGEINT: io->io_Flags &= ~IOF_QUICK; Forbid(); AddTail((struct List *)&u->ints, &io->io_Message.mn_Node); Permit(); return;
    case TD_REMCHANGEINT: { struct Node *n; Forbid(); for (n = (struct Node *)u->ints.mlh_Head; n->ln_Succ; n = n->ln_Succ) if (((struct IOStdReq *)n)->io_Data == io->io_Data) { Remove(n); break; } Permit(); break; }
    case TD_GETGEOMETRY: { struct DriveGeometry *g = io->io_Data; int s = u->size == 320L * TRK ? 22 : 11;
      g->dg_SectorSize = 512; g->dg_TotalSectors = 160 * s; g->dg_Cylinders = 80; g->dg_CylSectors = 2 * s; g->dg_Heads = 2; g->dg_TrackSectors = s;
      g->dg_BufMemType = MEMF_PUBLIC; g->dg_DeviceType = DG_DIRECT_ACCESS; g->dg_Flags = DGF_REMOVABLE; g->dg_Reserved = 0; io->io_Actual = sizeof *g; break; }
    case LAC_STATUS: { struct LAStatus *s = io->io_Data; int i; s->ls_Present = u->present; s->ls_Flags = u->flags; s->ls_Size = u->size; s->ls_Changes = u->changes; for (i = 0; i < 512; i++) s->ls_Name[i] = u->naam[i]; break; }
    default: io->io_Error = IOERR_NOCMD;
  }
  if (!(io->io_Flags & IOF_QUICK)) ReplyMsg(&io->io_Message);
}
