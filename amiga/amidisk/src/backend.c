/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Erik Vermeer - Love Shack Network */
/* backend.c - mounten, wisselen, starten en booten. Love Shack Network, MIT. */
#include "amidisk.h"
#include "lsnadf.h"
#include <devices/trackfile.h>
#include <clib/trackfile_protos.h>
#include <inline/trackfile.h>
struct Device *TrackFileBase; struct Drive drv[ND]; int backend; char fout[200];
static struct MsgPort *mp; static struct IOStdReq *io; static int tf_open; static char stijd[32];
void zet_fout(const char *f, ...) { va_list a; va_start(a, f); vsnprintf(fout, sizeof fout, f, a); va_end(a); }
int is_v44(void) { return WorkbenchBase && WorkbenchBase->lib_Version >= 44; }
const char *be_naam(void) { return backend == B_TRACKFILE ? "trackfile.device (AmigaOS 3.2)" : backend == B_LSNADF ? "lsnadf.device (LSN)" : T("geen", "none"); }

/* ---- lange paden: DOS kan niet meer dan 255 tekens per opdracht aan ---- */
BPTR lock_lang(const char *pad) {
  char deel[128]; const char *p = pad; BPTR l = 0, n, oud; int i;
  if (strlen(pad) < 200) return Lock((STRPTR)pad, ACCESS_READ);
  for (i = 0; p[i] && p[i] != ':'; i++) ; if (!p[i] || i > 100) return 0;
  memcpy(deel, p, i + 1); deel[i + 1] = 0; p += i + 1; if (!(l = Lock(deel, ACCESS_READ))) return 0;
  while (*p) { for (i = 0; p[i] && p[i] != '/'; i++) ; if (i > 126) { UnLock(l); return 0; }
    memcpy(deel, p, i); deel[i] = 0; p += i; if (*p == '/') p++;
    oud = CurrentDir(l); n = Lock(deel, ACCESS_READ); CurrentDir(oud); UnLock(l); if (!(l = n)) return 0; }
  return l;
}
BPTR open_lang(const char *pad) {
  char map[MAXPAD]; BPTR l, oud, f; char *s;
  if (strlen(pad) < 200) return Open((STRPTR)pad, MODE_OLDFILE);
  strncpy(map, pad, MAXPAD - 1); map[MAXPAD - 1] = 0; if (!(s = strrchr(map, '/'))) return 0;
  *s = 0; if (!(l = lock_lang(map))) return 0; oud = CurrentDir(l); f = Open(s + 1, MODE_OLDFILE); CurrentDir(oud); UnLock(l); return f;
}
int bestaat(const char *pad) { BPTR l = lock_lang(pad); if (l) UnLock(l); return l != 0; }
int kopieer(const char *a, const char *b) {
  BPTR f, g; UBYTE *buf; LONG n; int ok = 0; LONG blok = 22528;
  if (!(buf = AllocMem(blok, MEMF_ANY))) { zet_fout(T("Te weinig geheugen.", "Not enough memory.")); return 0; }
  if ((f = open_lang(a))) { if ((g = Open((STRPTR)b, MODE_NEWFILE))) { ok = 1;
      while ((n = Read(f, buf, blok)) > 0) if (Write(g, buf, n) != n) { ok = 0; break; }
      if (n < 0) ok = 0; Close(g); if (!ok) DeleteFile((STRPTR)b); } Close(f); }
  FreeMem(buf, blok); if (!ok) zet_fout(T("Kopieren naar %s mislukt (fout %ld).", "Copy to %s failed (error %ld)."), b, IoErr()); return ok;
}

/* ---- image beoordelen zonder te mounten ---- */
static ULONG L(const UBYTE *p) { return ((ULONG)p[0] << 24) | ((ULONG)p[1] << 16) | (p[2] << 8) | p[3]; }
/* zeg erbij als het hele volume ontbreekt, bijvoorbeeld een netwerkshare die niet gekoppeld is */
static void niet_open(const char *pad) {
  char n[40]; const char *p = strchr(pad, ':'); struct DosList *d; int er = 1;
  if (p && p > pad && p - pad < 39) { memcpy(n, pad, p - pad); n[p - pad] = 0; d = LockDosList(LDF_VOLUMES | LDF_ASSIGNS | LDF_DEVICES | LDF_READ); er = FindDosEntry(d, n, LDF_VOLUMES | LDF_ASSIGNS | LDF_DEVICES) != NULL; UnLockDosList(LDF_VOLUMES | LDF_ASSIGNS | LDF_DEVICES | LDF_READ); }
  if (er) zet_fout(T("Niet te openen: %s", "Cannot open: %s"), FilePart((STRPTR)pad)); else zet_fout(T("%s: is niet aangemeld. Koppel die eerst.", "%s: is not mounted. Connect it first."), n);
}
int bekijk(const char *pad, struct Info *i) {
  BPTR f = open_lang(pad); UBYTE *b; ULONG s = 0, o; int k, n, r = 0; memset(i, 0, sizeof *i);
  if (!f) { niet_open(pad); return 0; }
  if ((b = AllocMem(1024, MEMF_ANY))) {
    Seek(f, 0, OFFSET_END); i->grootte = Seek(f, 0, OFFSET_BEGINNING);
    if (i->grootte != 901120 && i->grootte != 1802240) zet_fout(T("Geen ADF van 880 KB of 1,76 MB (grootte: %ld bytes).", "Not an 880K or 1.76M ADF (size: %ld bytes)."), i->grootte);
    else if (Read(f, b, 1024) != 1024) zet_fout(T("Leesfout in de image.", "Read error in the image."));
    else { r = 1;
      for (k = 0; k < 1024; k += 4) { o = s; s += L(b + k); if (s < o) s++; }
      i->boot = s == 0xFFFFFFFF && !memcmp(b, "DOS", 3); i->ffs = b[3] & 1;
      /* gewone opstartblokken zoeken dos.library; de rest laadt meestal zelf sporen in */
      for (k = 12, n = 0; k < 1000 && !n; k++) if (!memcmp(b + k, "dos.library", 11)) n = 1; i->eigenboot = i->boot && !n;
      if (Seek(f, i->grootte / 2, OFFSET_BEGINNING) >= 0 && Read(f, b, 512) == 512 && L(b) == 2 && L(b + 508) == 1) {
        i->dos = 1; n = b[432]; if (n > 30) n = 30; memcpy(i->volume, b + 433, n); i->volume[n] = 0; } }
    FreeMem(b, 1024); }
  Close(f); return r;
}

/* ---- driver zoeken ---- */
static int laad_lsnadf(void) {      /* uit DEVS:, anders uit de eigen lade; altijd door het systeem (ramlib) laten laden */
  static char p[260]; BPTR l;
  if (!OpenDevice(LSNADF_NAME, 0, (struct IORequest *)io, 0)) return 1;
  if ((l = Lock("PROGDIR:", ACCESS_READ))) { if (NameFromLock(l, p, 200) && AddPart(p, LSNADF_NAME, sizeof p) && !OpenDevice(p, 0, (struct IORequest *)io, 0)) { UnLock(l); return 1; } UnLock(l); }
  return 0;
}
int be_start(void) {
  int i; char *v;
  if (!(mp = CreateMsgPort()) || !(io = (struct IOStdReq *)CreateIORequest(mp, sizeof(struct IOExtTD)))) return 0;
  for (i = 0; i < ND; i++) { memset(&drv[i], 0, sizeof drv[i]); drv[i].unit = -1; }
  v = GetVar("AmiDisk/Driver", stijd, sizeof stijd, 0) > 0 ? stijd : "";     /* alleen voor tests: LSNADF afdwingen */
  if (strcasecmp(v, "LSNADF") && !OpenDevice("trackfile.device", TFUNIT_CONTROL, (struct IORequest *)io, 0)) { TrackFileBase = io->io_Device; tf_open = 1; backend = B_TRACKFILE; }
  else if (laad_lsnadf()) { CloseDevice((struct IORequest *)io); backend = B_LSNADF; }
  else { backend = B_GEEN; zet_fout(T("Geen driver gevonden: DEVS:trackfile.device of lsnadf.device ontbreekt.", "No driver found: DEVS:trackfile.device or lsnadf.device is missing.")); return 0; }
  be_kijk(); return 1;
}
void be_stop(void) {
  if (tf_open) CloseDevice((struct IORequest *)io); tf_open = 0; if (io) DeleteIORequest((struct IORequest *)io); if (mp) DeleteMsgPort(mp); io = NULL; mp = NULL;
}
static LONG la_doe(int unit, UWORD cmd, APTR data) {
  LONG r = OpenDevice(LSNADF_NAME, unit, (struct IORequest *)io, 0); if (r) return r;
  io->io_Command = cmd; io->io_Data = data; io->io_Length = 0; io->io_Offset = 0; r = DoIO((struct IORequest *)io); CloseDevice((struct IORequest *)io); return r;
}
/* welke AmigaDOS-naam hoort bij deze unit? */
static int dos_naam(const char *driver, int unit, char *uit) {
  struct DosList *d = LockDosList(LDF_DEVICES | LDF_READ); int r = 0;
  while ((d = NextDosEntry(d, LDF_DEVICES))) { BPTR s = d->dol_misc.dol_handler.dol_Startup; struct FileSysStartupMsg *f; UBYTE *n;
    if (s < 64 || (s & 0xC0000000)) continue; f = BADDR(s); if (TypeOfMem(f) == 0 || f->fssm_Unit != unit || !f->fssm_Device || (f->fssm_Device & 0xC0000000)) continue;
    n = BADDR(f->fssm_Device); if (!TypeOfMem(n) || n[0] > 60 || strncasecmp(n + 1, driver, strlen(driver)) || (n[0] != strlen(driver) && n[1 + strlen(driver)])) continue;
    n = BADDR(d->dol_Name); if (n[0] > 6) continue; memcpy(uit, n + 1, n[0]); uit[n[0]] = 0; r = 1; break; }
  UnLockDosList(LDF_DEVICES | LDF_READ); return r;
}
static struct MsgPort *drv_taak(int d) { char n[10]; struct DosList *l; struct MsgPort *t = NULL; strcpy(n, drv[d].dev);
  l = LockDosList(LDF_DEVICES | LDF_READ); if ((l = FindDosEntry(l, n, LDF_DEVICES))) t = l->dol_Task; UnLockDosList(LDF_DEVICES | LDF_READ); return t; }
static int volume_van(int d, char *uit, int *locks) {
  struct MsgPort *t = drv_taak(d); struct DosList *l; int r = 0; uit[0] = 0; if (!t) return 0;
  l = LockDosList(LDF_VOLUMES | LDF_READ);
  while ((l = NextDosEntry(l, LDF_VOLUMES))) if (l->dol_Task == t) { UBYTE *n = BADDR(l->dol_Name); int k = n[0] > 31 ? 31 : n[0]; memcpy(uit, n + 1, k); uit[k] = 0; if (locks) *locks = l->dol_misc.dol_volume.dol_LockList != 0; r = 1; break; }
  UnLockDosList(LDF_VOLUMES | LDF_READ); return r;
}
int in_gebruik(int d) { char v[34]; int k = 0; return volume_van(d, v, &k) && k; }
void be_kijk(void) {
  int i, k = 0;
  if (backend == B_TRACKFILE) { struct TrackFileUnitData *u = TFGetUnitData(TFGUD_AllUnits), *p;
    for (i = 0; i < ND; i++) { drv[i].unit = -1; drv[i].er = 0; drv[i].dev[0] = 0; }
    for (p = u; p && k < ND; p = p->tfud_Next) { char n[8];
      if (!dos_naam("trackfile.device", p->tfud_UnitNumber, n)) continue;
      drv[k].unit = p->tfud_UnitNumber; strcpy(drv[k].dev, n); drv[k].er = p->tfud_MediumIsPresent != 0; drv[k].schrijf = p->tfud_IsWritable != 0;
      if (p->tfud_FileName && (!drv[k].image[0] || strcasecmp(FilePart(p->tfud_FileName), FilePart(drv[k].image)))) { strncpy(drv[k].image, p->tfud_FileName, MAXPAD - 1); drv[k].tijdelijk = !strncasecmp(drv[k].image, "RAM:AmiDisk/", 12) || !strncasecmp(drv[k].image, "Ram Disk:AmiDisk/", 17); }
      k++; }
    if (u) TFFreeUnitData(u);
  } else if (backend == B_LSNADF) { static struct LAStatus s;
    for (i = 0; i < ND; i++) { drv[i].er = 0; drv[i].unit = -1; if (!dos_naam(LSNADF_NAME, i, drv[i].dev)) { drv[i].dev[0] = 0; continue; }
      drv[i].unit = i; if (!la_doe(i, LAC_STATUS, &s)) { drv[i].er = s.ls_Present; drv[i].schrijf = (s.ls_Flags & LAF_WRITE) != 0; strncpy(drv[i].image, s.ls_Name, MAXPAD - 1); } } }
  for (i = 0; i < ND; i++) { if (!drv[i].er) { drv[i].image[0] = drv[i].volume[0] = 0; drv[i].tijdelijk = 0; } else volume_van(i, drv[i].volume, NULL); }
}
int vrije_drive(void) { int i; be_kijk(); for (i = 0; i < ND; i++) if (drv[i].unit >= 0 && !drv[i].er) return i; for (i = 0; i < ND; i++) if (drv[i].unit < 0) return i; return -1; }

/* ---- AmigaDOS-drive aanmaken ---- */
static int dos_erbij(const char *naam, const char *driver, int unit, int spt, int bootpri) {
  static ULONG p[24]; struct DeviceNode *n; int i; memset(p, 0, sizeof p);
  p[0] = (ULONG)naam; p[1] = (ULONG)driver; p[2] = unit; p[3] = 0; p[4] = 16; p[5] = 128; p[7] = 2; p[8] = 1; p[9] = spt; p[10] = 2; p[13] = 0; p[14] = 79; p[15] = 10;
  p[16] = MEMF_PUBLIC; p[17] = 0x200000; p[18] = 0x7FFFFFFE; p[19] = bootpri; p[20] = 0x444F5300; i = 0;
  if (!(n = MakeDosNode(p))) { zet_fout(T("Te weinig geheugen.", "Not enough memory.")); return 0; }
  /* het bestandssysteem uit de ROM wil op de oude manier starten: GlobalVec 0 en de stack in longwords. Met -1 loopt AmigaOS 3.2 later vast. */
  n->dn_StackSize = 600; n->dn_Priority = 10; n->dn_GlobalVec = 0; n->dn_SegList = ((struct DosLibrary *)DOSBase)->dl_Root->rn_FileHandlerSegment;
  if (!AddDosNode(bootpri, bootpri == -128 ? ADNF_STARTPROC : 0, n)) { zet_fout(T("Drive %s: kan niet aangemaakt worden.", "Cannot create drive %s:."), naam); return 0; }
  return 1;
}
static int naam_vrij(char *uit) { int i; struct DosList *d; for (i = 0; i < 10; i++) { sprintf(uit, "DA%d", i); d = LockDosList(LDF_ALL | LDF_READ); d = FindDosEntry(d, uit, LDF_ALL); UnLockDosList(LDF_ALL | LDF_READ); if (!d) return 1; } return 0; }
static const char *tf_fout(LONG e) {
  switch (e) { case TFERROR_DuplicateVolume: return T("Er is al een schijf met dezelfde naam en datum aangemeld.", "A disk with the same name and date is already mounted.");
    case TFERROR_DuplicateDisk: return T("Deze schijf zit al in een drive.", "This disk is already in a drive."); case TFERROR_AlreadyInUse: return T("Deze image is al in gebruik.", "This image is already in use.");
    case TFERROR_InvalidFileSize: case TFERROR_InvalidFile: return T("Geen geldige ADF.", "Not a valid ADF."); case TFERROR_OutOfMemory: return T("Te weinig geheugen.", "Not enough memory."); }
  return NULL;
}
int be_erin(int d, const char *pad, int schrijf, int ram) {
  struct Info inf; char naam[8]; LONG e; int spt;
  if (d < 0 || d >= ND) { zet_fout("drive %d?", d); return 0; } if (!bekijk(pad, &inf)) return 0; spt = inf.grootte == 901120 ? 11 : 22;
  if (backend == B_TRACKFILE) { LONG un = drv[d].unit;
    struct TagItem st[] = { { TF_DriveType, spt == 11 ? DRIVE3_5 : DRIVE3_5_150RPM }, { TAG_DONE, 0 } };
    if (un < 0) { un = TFStartUnitTagList(TFSU_NextAvailableUnit, st); if (un < 0) { zet_fout(T("trackfile.device start niet (fout %ld).", "trackfile.device does not start (error %ld)."), un); return 0; }
      if (!naam_vrij(naam) || !dos_erbij(naam, "trackfile.device", un, spt, -128)) { TFStopUnitTagList(un, NULL); return 0; } }
    { BPTR fh = strlen(pad) < 200 ? 0 : open_lang(pad);
      struct TagItem in[] = { { fh ? TF_ImageFileHandle : TF_ImageFileName, fh ? (ULONG)fh : (ULONG)pad }, { TF_WriteProtected, !schrijf }, { TF_EnableUnitCache, TRUE }, { TF_PrefillUnitCache, ram != 0 }, { TAG_DONE, 0 } };
      e = TFInsertMediaTagList(un, in);
      if (e) { const char *t = tf_fout(e); if (fh) Close(fh); if (t) zet_fout("%s", t); else zet_fout(T("Aanmelden mislukt (fout %ld).", "Mount failed (error %ld)."), e); be_kijk(); return 0; } }
    be_kijk(); for (d = 0; d < ND; d++) if (drv[d].unit == un) break; if (d == ND) { zet_fout(T("Drive niet gevonden.", "Drive not found.")); return 0; }
  } else { struct LAInsert in; BPTR f; int un = d;
    if (!(f = open_lang(pad))) { zet_fout(T("Niet te openen.", "Cannot open.")); return 0; }
    in.la_File = f; in.la_Flags = (schrijf ? LAF_WRITE : 0) | (ram ? LAF_RAM : 0); in.la_Name = (STRPTR)pad;
    if ((e = la_doe(un, LAC_INSERT, &in))) { zet_fout(T("Aanmelden mislukt (fout %ld).", "Mount failed (error %ld)."), e); return 0; }
    if (drv[d].unit < 0) { if (!naam_vrij(naam)) { zet_fout(T("Geen drivenaam vrij.", "No free drive name.")); la_doe(un, LAC_EJECT, NULL); return 0; } if (!dos_erbij(naam, LSNADF_NAME, un, spt, -128)) { la_doe(un, LAC_EJECT, NULL); return 0; } }
    be_kijk(); }
  strncpy(drv[d].image, pad, MAXPAD - 1); drv[d].tijdelijk = !strncasecmp(pad, "RAM:AmiDisk/", 12); return d + 1;
}
int wacht_volume(int d, int tiende) { while (tiende-- > 0) { if (volume_van(d, drv[d].volume, NULL)) return 1; Delay(5); } return 0; }
int be_eruit(int d, int forceer) {
  char weg[MAXPAD]; LONG e; if (drv[d].unit < 0 || !drv[d].er) return 1;
  if (!forceer && in_gebruik(d)) { zet_fout(T("%s: is nog in gebruik. Sluit vensters en programma's van deze schijf.", "%s: is still in use. Close windows and programs of this disk."), drv[d].dev); return 0; }
  strcpy(weg, drv[d].tijdelijk ? drv[d].image : "");
  if (backend == B_TRACKFILE) { struct TagItem t[] = { { TF_Timeout, 3 }, { TAG_DONE, 0 } }; e = TFEjectMediaTagList(drv[d].unit, t); if (e == TFERROR_NoMediumPresent) e = 0; }
  else e = la_doe(drv[d].unit, LAC_EJECT, NULL);
  if (e) { zet_fout(T("Uitwerpen mislukt (fout %ld).", "Eject failed (error %ld)."), e); return 0; }
  if (weg[0]) DeleteFile(weg); drv[d].image[0] = 0; be_kijk(); return 1;
}

/* ---- starten zoals Workbench ---- */
struct WBStart { struct WBStartup sm; struct WBArg arg[2]; };
static struct MsgPort *wbport; static int lopend;
static void ruim_wb(void) { struct WBStart *m; while (wbport && (m = (struct WBStart *)GetMsg(wbport))) { int i; for (i = 0; i < m->sm.sm_NumArgs; i++) { if (m->arg[i].wa_Lock) UnLock(m->arg[i].wa_Lock); free(m->arg[i].wa_Name); } UnLoadSeg(m->sm.sm_Segment); FreeMem(m, sizeof *m); lopend--; } }
int wb_lopend(void) { ruim_wb(); return lopend; }
static int start_eigen(const char *pad) {   /* Workbench 2.x/3.x: zelf een WBStartup-bericht sturen */
  char tool[MAXPAD], map[MAXPAD]; struct DiskObject *o; ULONG st = 8192; int project = 0; BPTR seg, l; struct WBStart *m; struct Process *p; char *s;
  if (!wbport && !(wbport = CreateMsgPort())) return 0; ruim_wb(); strcpy(tool, pad);
  if ((o = GetDiskObject((STRPTR)pad))) { if (o->do_StackSize > st) st = o->do_StackSize; if (o->do_Type == WBPROJECT && o->do_DefaultTool) { strcpy(tool, o->do_DefaultTool); project = 1; } FreeDiskObject(o); }
  if (project && !strpbrk(tool, ":/")) { char t[MAXPAD]; static const char *w[] = { "SYS:Utilities/", "SYS:System/", "SYS:Tools/", "C:", NULL }; int i;
    strcpy(map, pad); s = PathPart(map); *s = 0; strcpy(t, map); AddPart(t, tool, MAXPAD); if (bestaat(t)) strcpy(tool, t); else for (i = 0; w[i]; i++) { sprintf(t, "%s%s", w[i], tool); if (bestaat(t)) { strcpy(tool, t); break; } } }
  if (!(seg = LoadSeg(tool))) { zet_fout(T("%s is geen programma of kan niet laden.", "%s is not a program or cannot load."), FilePart(tool)); return 0; }
  if (!(m = AllocMem(sizeof *m, MEMF_PUBLIC | MEMF_CLEAR))) { UnLoadSeg(seg); return 0; }
#define ARG(k, q) strcpy(map, q); s = PathPart(map); *s = 0; l = Lock(map, ACCESS_READ); m->arg[k].wa_Lock = l; m->arg[k].wa_Name = strdup(FilePart((STRPTR)q))
  ARG(0, tool); m->sm.sm_NumArgs = 1; if (project) { ARG(1, pad); m->sm.sm_NumArgs = 2; }
  m->sm.sm_ArgList = m->arg; m->sm.sm_Segment = seg; m->sm.sm_Message.mn_ReplyPort = wbport; m->sm.sm_Message.mn_Length = sizeof m->sm; m->sm.sm_Message.mn_Node.ln_Type = NT_MESSAGE;
  p = CreateNewProcTags(NP_Seglist, seg, NP_FreeSeglist, FALSE, NP_StackSize, st, NP_Name, (ULONG)m->arg[0].wa_Name, NP_Input, 0, NP_Output, 0, NP_CloseInput, FALSE, NP_CloseOutput, FALSE, NP_CopyVars, FALSE, NP_CurrentDir, DupLock(m->arg[project].wa_Lock), TAG_DONE);
  if (!p) { UnLoadSeg(seg); FreeMem(m, sizeof *m); zet_fout(T("Starten mislukt.", "Start failed.")); return 0; }
  m->sm.sm_Process = &p->pr_MsgPort; lopend++; PutMsg(&p->pr_MsgPort, &m->sm.sm_Message); return 1;
}
int start_wb(const char *pad) {
  if (is_v44() && OpenWorkbenchObjectA((STRPTR)pad, NULL)) return 1;
  return start_eigen(pad);
}

/* ---- volgende schijf van een set ----
 * Herkent "Disk 1", "(Disk 2 of 6)(Naam)" met een eigen map per schijf (TOSEC), "Spel_1", "Spel A" en "Spel _A". */
static int cijfer(char c) { return c >= '0' && c <= '9'; }
static int letter(char c) { c |= 32; return c >= 'a' && c <= 'z'; }
static int merk(const char *b, int *van, int *tot) {      /* plaats van het schijfnummer in een bestandsnaam zonder pad */
  static const char *w[] = { "disk", "disc", "side", "part", NULL }; int i, p, q, n = strlen(b), e;
  for (i = 0; w[i]; i++) for (p = 0; p + 4 < n; p++) if (!strncasecmp(b + p, w[i], 4)) { q = p + 4; if (!strncasecmp(b + q, "ette", 4)) q += 4; while (b[q] == ' ' || b[q] == '_' || b[q] == '-' || b[q] == '#') q++;
        if (cijfer(b[q])) { for (e = q; cijfer(b[e]); e++) ; *van = q; *tot = e; return 1; } if (letter(b[q]) && !letter(b[q + 1])) { *van = q; *tot = q + 1; return 1; } }
  e = n; if (n > 4 && b[n - 4] == '.') e = n - 4; p = e; while (p > 1 && cijfer(b[p - 1])) p--; if (p < e && e - p < 3) { *van = p; *tot = e; return 1; }
  if (e > 2 && letter(b[e - 1]) && !letter(b[e - 2])) { *van = e - 1; *tot = e; return 1; }
  return 0;
}
static void kaal(const char *s, int n, char *u) { while (n-- > 0 && *s) { if (*s != ' ' && *s != '_' && *s != '-') *u++ = *s | (letter(*s) ? 32 : 0); s++; } *u = 0; }
int volgende_disk(const char *pad, int stap, char *uit) {
  const char *b = FilePart((STRPTR)pad); char nr[8], doel[160], k[160], map[MAXPAD]; int van, tot, hoog, l, r = 0; struct FileInfoBlock *f; BPTR lk; char *s;
  if (strlen(b) > 120 || !merk(b, &van, &tot)) return 0;
  if (cijfer(b[van])) { int v = 0, i; for (i = van; i < tot; i++) v = v * 10 + b[i] - '0'; v += stap; if (v < 0) return 0; sprintf(nr, "%0*d", tot - van, v); }
  else { int v = (b[van] | 32) + stap; if (v < 'a' || v > 'z') return 0; nr[0] = v; nr[1] = 0; }
  kaal(b, van, doel); strcat(doel, nr); l = strlen(doel); if (!(f = AllocDosObject(DOS_FIB, NULL))) return 0;
  for (hoog = 0; hoog < 2 && !r; hoog++) { strcpy(map, pad); s = PathPart(map); *s = 0; if (hoog) { s = PathPart(map); if (!*s) break; *s = 0; }
    if (!(lk = lock_lang(map))) continue;
    if (Examine(lk, f)) while (!r && ExNext(lk, f)) { int v2, t2; if (strlen(f->fib_FileName) > 120 || !merk(f->fib_FileName, &v2, &t2)) continue;
        kaal(f->fib_FileName, t2, k); if (strncmp(k, doel, l) || k[l]) continue; if (strlen(map) + 2 * strlen(f->fib_FileName) + 8 > MAXPAD) continue;
        strcpy(uit, map); AddPart(uit, f->fib_FileName, MAXPAD);
        if (f->fib_DirEntryType > 0) { if (!hoog) continue; AddPart(uit, f->fib_FileName, MAXPAD); strcat(uit, ".adf"); r = bestaat(uit); }
        else r = !strcasecmp(uit + strlen(uit) - 4, ".adf"); }
    UnLock(lk); }
  FreeDosObject(DOS_FIB, f); return r;
}

/* ---- booten ---- */
int boot_ram(const char *pad) {          /* opstartbare RAM-schijf via ramdrive.device; overleeft een reset */
  struct Info inf; struct DosList *d; BPTR f; UBYTE *b; int t, ok = 1; static char r[] = "RAD";
  if (!bekijk(pad, &inf)) return 0; if (inf.grootte != 901120) { zet_fout(T("Alleen 880 KB-schijven kunnen zo starten.", "Only 880K disks can boot this way.")); return 0; }
  if (!inf.boot) { zet_fout(T("Deze schijf heeft geen opstartblok.", "This disk has no boot block.")); return 0; }
  d = LockDosList(LDF_ALL | LDF_READ); d = FindDosEntry(d, r, LDF_ALL); UnLockDosList(LDF_ALL | LDF_READ);
  if (d) { zet_fout(T("Er is al een RAD:. Zet de Amiga uit en aan en probeer het opnieuw.", "RAD: already exists. Power-cycle the Amiga and try again.")); return 0; }
  if (AvailMem(MEMF_ANY) < 1200000) { zet_fout(T("Te weinig geheugen: 1,2 MB vrij nodig.", "Not enough memory: 1.2 MB free needed.")); return 0; }
  if (!(f = open_lang(pad))) return 0; if (!(b = AllocMem(11264, MEMF_ANY))) { Close(f); return 0; }
  { int oud = backend; backend = B_GEEN; ok = dos_erbij(r, "ramdrive.device", 0, 11, 120); backend = oud; }
  if (ok && (ok = !OpenDevice("ramdrive.device", 0, (struct IORequest *)io, 0))) { BPTR fh; (void)fh;
    for (t = 0; t < 80 && ok; t++) { ok = Read(f, b, 11264) == 11264; io->io_Command = CMD_WRITE; io->io_Data = b; io->io_Length = 11264; io->io_Offset = t * 11264; if (ok) ok = !DoIO((struct IORequest *)io); }
    for (Seek(f, 0, OFFSET_BEGINNING), t = 0; t < 80 && ok; t++) { UBYTE *c = AllocMem(11264, MEMF_ANY); if (!c) break; ok = Read(f, b, 11264) == 11264; io->io_Command = CMD_READ; io->io_Data = c; io->io_Length = 11264; io->io_Offset = t * 11264; if (ok) ok = !DoIO((struct IORequest *)io) && !memcmp(b, c, 11264); FreeMem(c, 11264); }
    CloseDevice((struct IORequest *)io); if (!ok) zet_fout(T("De RAM-schijf kon niet gevuld worden.", "Could not fill the RAM disk.")); }
  else if (!fout[0]) zet_fout("ramdrive.device: %s", T("niet beschikbaar", "not available"));
  Close(f); FreeMem(b, 11264); return ok;
}
int naar_diskette(const char *pad, int unit, void (*vg)(int)) {
  struct Info inf; BPTR f; UBYTE *b, *c; int t, ok = 1; char dn[6]; struct IOExtTD *x;
  if (!bekijk(pad, &inf)) return 0; if (inf.grootte != 901120) { zet_fout(T("Alleen 880 KB-schijven.", "880K disks only.")); return 0; }
  sprintf(dn, "DF%d:", unit); if (!(f = open_lang(pad))) return 0;
  b = AllocMem(11264, MEMF_CHIP); c = AllocMem(11264, MEMF_CHIP);
  if (!b || !c || OpenDevice("trackdisk.device", unit, (struct IORequest *)io, 0)) { zet_fout(T("Drive %s is niet beschikbaar.", "Drive %s is not available."), dn); Close(f); if (b) FreeMem(b, 11264); if (c) FreeMem(c, 11264); return 0; }
  Inhibit(dn, DOSTRUE); x = (struct IOExtTD *)io;
#define DOE(k, d, l, o) (io->io_Command = k, io->io_Data = d, io->io_Length = l, io->io_Offset = o, DoIO((struct IORequest *)io))
  if (DOE(TD_CHANGESTATE, 0, 0, 0) || io->io_Actual) { zet_fout(T("Geen diskette in %s", "No disk in %s"), dn); ok = 0; }
  else if (DOE(TD_PROTSTATUS, 0, 0, 0) || io->io_Actual) { zet_fout(T("De diskette in %s is beveiligd.", "The disk in %s is write protected."), dn); ok = 0; }
  for (t = 0; t < 80 && ok; t++) { if (vg) vg(t); if (Read(f, b, 11264) != 11264) { zet_fout(T("Leesfout in de image.", "Read error in the image.")); ok = 0; break; }
    if (DOE(TD_FORMAT, b, 11264, t * 11264) || DOE(CMD_UPDATE, 0, 0, 0) || DOE(CMD_CLEAR, 0, 0, 0) || DOE(CMD_READ, c, 11264, t * 11264) || memcmp(b, c, 11264)) { zet_fout(T("Schrijffout op cilinder %d (fout %d).", "Write error on cylinder %d (error %d)."), t, (int)io->io_Error); ok = 0; } }
  DOE(TD_MOTOR, 0, 0, 0); (void)x; Inhibit(dn, DOSFALSE); CloseDevice((struct IORequest *)io); Close(f); FreeMem(b, 11264); FreeMem(c, 11264); return ok;
}
/* UAE/Amiberry (THEA1200): de emulator een image in de echte DF0: laten leggen */
static LONG uaelib(LONG idx, const char *cmd, char *uit, ULONG n) {   /* functie 82: instellingen opvragen of wijzigen */
  LONG (*f)(ULONG, LONG, const char *, ULONG, char *, ULONG) = (void *)0xF0FF60; uit[0] = 0; return f(82, idx, cmd, strlen(cmd) + 1, uit, n); }
int uae_aanwezig(void) { return OpenResource("uae.resource") != NULL && *(volatile UWORD *)0xF0FF60 != 0 && *(volatile UWORD *)0xF0FF60 != 0xFFFF; }
/* zoek een schrijfbare map die de emulator met de host deelt: uit de instelling AmiDisk/HostMap (VOL:=/pad) of uit de draaiende configuratie */
int uae_map(char *vol, char *host) {
  static char r[1024]; char h[300], *p, *q; int i;
  if (GetVar("AmiDisk/HostMap", h, sizeof h, 0) > 0 && (p = strchr(h, '='))) { *p++ = 0; strcpy(vol, h); strcpy(host, p); return bestaat(vol); }
  if (uaelib(-1, "filesystem2", r, sizeof r) != -1) return 0;
  for (i = 0; i < 12; i++) { char sys[60]; BPTR l; if (uaelib(i, "", r, sizeof r) != -1 || !r[0]) break; p = r; if (!strncmp(p, "filesystem2=", 12)) p += 12;
    if (strncmp(p, "rw,", 3) || !(p = strchr(p + 3, ':')) || !(q = strchr(++p, ':')) || q - p > 60) continue;      /* rw,DEV:Volume:/pad,prio */
    memcpy(vol, p, q - p + 1); vol[q - p + 1] = 0; strncpy(host, q + 1, 250); host[250] = 0; if (host[0] == '"') memmove(host, host + 1, strlen(host)); if ((q = strrchr(host, ','))) *q = 0; if ((q = strrchr(host, '"'))) *q = 0;
    sys[0] = 0; if ((l = Lock("SYS:", ACCESS_READ))) { NameFromLock(l, sys, sizeof sys); UnLock(l); } if (!strcasecmp(sys, vol)) continue;      /* niet op de systeemschijf */
    if (bestaat(vol) && !strchr(host, ' ')) return 1; }
  return 0;
}
int uae_disk(const char *pad) {
  static char vol[80], host[300], a[120], opt[420], uit[256], nu[MAXPAD], nx[MAXPAD]; struct Info inf; int k;
  if (!uae_aanwezig()) { zet_fout(T("Alleen op de THEA1200 of in een emulator.", "Only on THEA1200 or in an emulator.")); return 0; }
  if (!bekijk(pad, &inf)) return 0;
  if (!uae_map(vol, host)) { zet_fout(T("De emulator deelt geen schrijfbare map met de Amiga.", "The emulator shares no writable folder with the Amiga.")); return 0; }
  if (host[strlen(host) - 1] == '/') host[strlen(host) - 1] = 0;
  for (k = 0; k < 4; k++) { sprintf(opt, "floppy%d \"\"", k); uaelib(-1, opt, uit, sizeof uit); } Delay(50);
  for (strcpy(nu, pad), k = 0; k < 4; k++) {      /* de hele set: schijf 1 in DF0:, 2 in DF1:, ... */
    sprintf(a, "%sAmiDisk%d.adf", vol, k); if (!kopieer(nu, a)) { if (!k) return 0; break; } SetProtection(a, 0);
    sprintf(opt, "floppy%dtype 0", k); uaelib(-1, opt, uit, sizeof uit); sprintf(opt, "floppy%d \"%s/AmiDisk%d.adf\"", k, host, k); uaelib(-1, opt, uit, sizeof uit);
    if (!volgende_disk(nu, 1, nx)) break; strcpy(nu, nx); }
  Delay(100); return 1;
}
