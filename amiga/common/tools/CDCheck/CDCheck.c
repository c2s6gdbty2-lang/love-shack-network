/*
 * CDCheck 1.1 - alleen-lezen hulpprogramma voor het Sony-VAIO-CDROM-pakket
 *
 * Neemt de PC-kaart NOOIT in bezit en schrijft alleen naar een bestand als INV= dat vraagt
 * (en naar ENV:<VAR>). Alle functies uit 1.0 werken ongewijzigd.
 *
 *   NAME=CD0       rc 0 = geen DOS-apparaat CD0:, 5 = bestaat met pcmciacd.device, 10 = iets anders
 *   MEM            rc 0 = PCMCIA-gebied $600000-$A5FFFF vrij, 5 = overlap
 *   SLOT           rc 0 = kaart in de sleuf, 5 = leeg, 10 = geen card.resource
 *   FILEVER=f      versie ($VER of RomTag); VAR = versie*65536+revisie
 *   USES=drv       DOS-apparaten met deze driver; rc 5 = gevonden; VAR = eerste naam of "-"
 *   CRC=f [EXPECT=xxxxxxxx]
 *                  CRC-32 (zoals zip/zlib); zonder EXPECT: VAR = crc (8 hex);
 *                  met EXPECT: rc 0 = gelijk, 10 = anders, 20 = onleesbaar
 *   VERIFY=lijst [BASE=map] [FOUTVAR=naam]
 *                  regels "crc grootte pad" (# = commentaar); rc 0 = alles goed, 10 = fout;
 *                  FOUTVAR = eerste foute pad (of "-")
 *   PROFIEL        rc 0; VAR = POWERAMIGA | A1200 | A600 | ONBEKEND (+ details op het scherm)
 *   OSENV          rc 0; VAR = CAFFEINEOS | AOS32 | AOS39 | AOS31 | ONBEKEND
 *   VOLCHECK       C: L: S: DEVS: LIBS: op hetzelfde volume als SYS:? rc 0 = ja, 10 = nee;
 *                  VAR = eerste afwijkende assign of "-"
 *   SAMEVOL=pad    rc 0 = op het SYS:-volume, 10 = ander volume, 20 = bestaat niet
 *   INV=uit PATHS=pad...
 *                  inventaris (crc grootte pad) van bestanden/laden (niet recursief) naar "uit"
 *   CMP=a TO=b     vergelijkt twee inventarissen; rc 0 = gelijk, 10 = verschil
 *   MOUNTSCAN=map [DRIVER=pcmciacd.device]
 *                  mountbestanden (en iconen) in map die de driver noemen; rc 5 = gevonden;
 *                  VAR = eerste naam of "-"
 *   KS             VAR = Kickstart-versie als "versie.revisie" (bv. 47.115)
 *   QUIET, VAR=naam (zet uitslag in ENV:naam en eindigt met rc 0)
 *
 * Bouw: m68k-amigaos-gcc -m68000 -Os -noixemul (libnix), 68000-code.
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/execbase.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <dos/filehandler.h>
#include <resources/card.h>
#include <libraries/configvars.h>
#include <libraries/expansionbase.h>
#include <graphics/gfxbase.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/expansion.h>
#include <exec/resident.h>
#include <clib/cardres_protos.h>
#include <inline/cardres.h>

const char verstag[] = "$VER: CDCheck 1.2 (23.12.2026)";
extern struct ExecBase *SysBase;
struct Library *CardResource = NULL;
struct ExpansionBase *ExpansionBase = NULL;

#define PC_LO 0x00600000UL
#define PC_HI 0x00A5FFFFUL
#define EMU68_MANUF 0x6D73
enum { A_NAME, A_MEM, A_SLOT, A_QUIET, A_VAR, A_FILEVER, A_USES, A_CRC, A_EXPECT, A_VERIFY, A_BASE,
       A_FOUTVAR, A_PROFIEL, A_OSENV, A_VOLCHECK, A_SAMEVOL, A_INV, A_CMP, A_TO, A_MOUNTSCAN,
       A_DRIVER, A_KS, A_PATHS, A_N };
static const char tmpl[] = "NAME/K,MEM/S,SLOT/S,QUIET/S,VAR/K,FILEVER/K,USES/K,CRC/K,EXPECT/K,VERIFY/K,BASE/K,"
  "FOUTVAR/K,PROFIEL/S,OSENV/S,VOLCHECK/S,SAMEVOL/K,INV/K,CMP/K,TO/K,MOUNTSCAN/K,DRIVER/K,KS/S,PATHS/M";
static char strres[128] = "-";      /* tekstuitslag voor VAR */
static int strset = 0;
static ULONG vnum = 0;
static LONG quiet = 0;

static void out(const char *fmt, ...)
{
  if (!quiet) VPrintf((CONST_STRPTR)fmt, (APTR)(((ULONG *)&fmt) + 1));
}
static void setstr(const char *s)
{
  int i;
  for (i = 0; s[i] && i < 126; i++) strres[i] = s[i];
  strres[i] = 0; strset = 1;
}
static int slen(const char *s) { int n = 0; while (s[n]) n++; return n; }
static int ieq(const char *a, const char *b, int n)
{
  int i;
  for (i = 0; i < n; i++) {
    char x = a[i], y = b[i];
    if (x >= 'a' && x <= 'z') x -= 32;
    if (y >= 'a' && y <= 'z') y -= 32;
    if (x != y) return 0;
    if (!x) return 1;
  }
  return 1;
}
static char up(char c) { return (c >= 'a' && c <= 'z') ? c - 32 : c; }

/* ------------------------------------------------------------------ CRC-32 */
static ULONG crctab[256];
static void crcinit(void)
{
  ULONG i, j, c;
  for (i = 0; i < 256; i++) {
    c = i;
    for (j = 0; j < 8; j++) c = (c & 1) ? (0xEDB88320UL ^ (c >> 1)) : (c >> 1);
    crctab[i] = c;
  }
}
/* rc 0 = gelezen; crc en grootte via de pointers */
static int filecrc(const char *path, ULONG *crc, LONG *size)
{
  BPTR fh = Open((STRPTR)path, MODE_OLDFILE);
  UBYTE *buf;
  LONG n, tot = 0, i;
  ULONG c = 0xFFFFFFFFUL;
  if (!fh) return 20;
  buf = AllocMem(8192, MEMF_ANY);
  if (!buf) { Close(fh); return 20; }
  while ((n = Read(fh, buf, 8192)) > 0) {
    for (i = 0; i < n; i++) c = crctab[(c ^ buf[i]) & 0xFF] ^ (c >> 8);
    tot += n;
  }
  FreeMem(buf, 8192);
  Close(fh);
  if (n < 0) return 20;
  *crc = c ^ 0xFFFFFFFFUL; *size = tot;
  return 0;
}
static void hex8(ULONG v, char *s)
{
  int i;
  for (i = 7; i >= 0; i--) { int d = v & 15; s[i] = d < 10 ? '0' + d : 'a' + d - 10; v >>= 4; }
  s[8] = 0;
}
static ULONG parsehex(const char *s)
{
  ULONG v = 0;
  while (*s) {
    char c = up(*s++);
    if (c >= '0' && c <= '9') v = (v << 4) | (c - '0');
    else if (c >= 'A' && c <= 'F') v = (v << 4) | (c - 'A' + 10);
    else break;
  }
  return v;
}

static int cmd_crc(char *path, char *expect)
{
  ULONG crc; LONG size; char h[9];
  if (filecrc(path, &crc, &size)) { out("ONLEESBAAR %s\n", (ULONG)path); setstr("-"); return 20; }
  hex8(crc, h);
  if (!expect) { out("CRC %s %ld %s\n", (ULONG)h, size, (ULONG)path); setstr(h); return 0; }
  if (crc == parsehex(expect)) { out("GOED %s %s\n", (ULONG)h, (ULONG)path); return 0; }
  out("FOUT %s verwacht %s: %s\n", (ULONG)h, (ULONG)expect, (ULONG)path);
  return 10;
}

/* lijst: "crc grootte pad" per regel */
static int cmd_verify(char *list, char *base, char *foutvar)
{
  BPTR fh = Open((STRPTR)list, MODE_OLDFILE);
  char line[300], path[400], first[128] = "-";
  int nfout = 0, ngoed = 0;
  if (!fh) { out("FOUT lijst %s niet leesbaar\n", (ULONG)list); if (foutvar) SetVar((STRPTR)foutvar, (STRPTR)list, -1, GVF_GLOBAL_ONLY); return 20; }
  while (FGets(fh, (STRPTR)line, sizeof(line) - 1)) {
    char *p = line, *crcs, *sizes, *rel;
    ULONG want, crc; LONG wsize = 0, size;
    int l = slen(line);
    while (l && (line[l - 1] == '\n' || line[l - 1] == '\r')) line[--l] = 0;
    if (!line[0] || line[0] == '#') continue;
    crcs = p; while (*p && *p != ' ') p++; if (*p) *p++ = 0;
    sizes = p; while (*p && *p != ' ') p++; if (*p) *p++ = 0;
    rel = p;
    want = parsehex(crcs);
    while (*sizes >= '0' && *sizes <= '9') wsize = wsize * 10 + (*sizes++ - '0');
    path[0] = 0;
    if (base) {
      int k = 0; char *b = base;
      while (*b && k < 300) path[k++] = *b++;
      path[k] = 0;
      AddPart((STRPTR)path, (STRPTR)rel, sizeof(path));
    } else { int k = 0; while (rel[k] && k < 398) { path[k] = rel[k]; k++; } path[k] = 0; }
    if (filecrc(path, &crc, &size) || crc != want || size != wsize) {
      char h[9]; hex8(crc, h);
      out("FOUT %s\n", (ULONG)path);
      if (!nfout) { int k; for (k = 0; rel[k] && k < 126; k++) first[k] = rel[k]; first[k] = 0; }
      nfout++;
    } else ngoed++;
  }
  Close(fh);
  if (foutvar) SetVar((STRPTR)foutvar, (STRPTR)first, -1, GVF_GLOBAL_ONLY);
  out("VERIFY %ld goed, %ld fout\n", (LONG)ngoed, (LONG)nfout);
  return nfout ? 10 : (ngoed ? 0 : 10);
}

/* ------------------------------------------------------------------ 1.0-functies */
static void devname(struct DosList *dl, char *dev)
{
  dev[0] = 0;
  if ((ULONG)dl->dol_misc.dol_handler.dol_Startup > 0x400) {
    struct FileSysStartupMsg *fs = (struct FileSysStartupMsg *)BADDR(dl->dol_misc.dol_handler.dol_Startup);
    if (TypeOfMem(fs) && fs->fssm_Device && TypeOfMem(BADDR(fs->fssm_Device))) {
      UBYTE *b = (UBYTE *)BADDR(fs->fssm_Device);
      int l = b[0], i;
      if (l > 62) l = 62;
      for (i = 0; i < l; i++) dev[i] = b[i + 1];
      dev[l] = 0;
    }
  }
}
static int cmd_uses(char *drv)
{
  struct DosList *dl;
  char dev[64];
  int n = 0, l = slen(drv);
  dl = LockDosList(LDF_DEVICES | LDF_READ);
  while ((dl = NextDosEntry(dl, LDF_DEVICES)) != NULL) {
    devname(dl, dev);
    if (dev[0] && ieq(dev, drv, l + 1)) {
      UBYTE *nm = (UBYTE *)BADDR(dl->dol_Name);
      int k, nl = nm[0] > 38 ? 38 : nm[0];
      char t[40];
      for (k = 0; k < nl; k++) t[k] = nm[k + 1];
      t[nl] = 0;
      if (!n) setstr(t);
      out("GEBRUIKT %s: gebruikt %s\n", (ULONG)t, (ULONG)drv);
      n++;
    }
  }
  UnLockDosList(LDF_DEVICES | LDF_READ);
  if (!n) { setstr("-"); out("GEEN apparaat gebruikt %s\n", (ULONG)drv); return 0; }
  return 5;
}
static int cmd_name(char *nm)
{
  struct DosList *dl;
  char want[40], dev[64];
  int n = 0, rc = 0, found = 0;
  while (nm[n] && nm[n] != ':' && n < 38) { want[n] = nm[n]; n++; }
  want[n] = 0;
  if (!n) { out("FOUT: lege naam\n"); return 20; }
  dev[0] = 0;
  dl = LockDosList(LDF_DEVICES | LDF_READ);
  dl = FindDosEntry(dl, (STRPTR)want, LDF_DEVICES);
  if (dl) { found = 1; devname(dl, dev); }
  UnLockDosList(LDF_DEVICES | LDF_READ);
  if (!found) { out("VRIJ %s: bestaat niet\n", (ULONG)want); return 0; }
  if (ieq(dev, "pcmciacd.device", 16)) { out("PCMCIACD %s: bestaat al en gebruikt pcmciacd.device\n", (ULONG)want); rc = 5; }
  else { out("BEZET %s: bestaat al (device: %s)\n", (ULONG)want, (ULONG)(dev[0] ? dev : "onbekend")); rc = 10; }
  return rc;
}
static int cmd_mem(void)
{
  struct MemHeader *mh;
  int overlap = 0;
  Forbid();
  for (mh = (struct MemHeader *)SysBase->MemList.lh_Head; mh->mh_Node.ln_Succ;
       mh = (struct MemHeader *)mh->mh_Node.ln_Succ) {
    ULONG lo = (ULONG)mh->mh_Lower, hi = (ULONG)mh->mh_Upper - 1;
    if (!(mh->mh_Attributes & MEMF_CHIP) && lo <= PC_HI && hi >= PC_LO) overlap++;
  }
  Permit();
  ExpansionBase = (struct ExpansionBase *)OpenLibrary((STRPTR)"expansion.library", 33);
  if (ExpansionBase) {
    struct ConfigDev *cd = NULL;
    while ((cd = FindConfigDev(cd, -1, -1)) != NULL) {
      ULONG lo = (ULONG)cd->cd_BoardAddr, hi = lo + cd->cd_BoardSize - 1;
      if (!(cd->cd_Flags & CDF_SHUTUP) && lo <= PC_HI && hi >= PC_LO) overlap++;
    }
    CloseLibrary((struct Library *)ExpansionBase); ExpansionBase = NULL;
  }
  if (overlap) { out("OVERLAP geheugen of uitbreiding in $600000-$A5FFFF: PCMCIA-sleuf niet bruikbaar\n"); return 5; }
  out("OK PCMCIA-gebied $600000-$A5FFFF is vrij\n");
  return 0;
}
static int cmd_slot(void)
{
  UBYTE st;
  CardResource = (struct Library *)OpenResource((STRPTR)CARDRESNAME);
  if (!CardResource) { out("GEENPOORT card.resource ontbreekt (geen PCMCIA-sleuf)\n"); return 10; }
  st = ReadCardStatus();
  if (st & CARD_STATUSF_CCDET) { out("KAART er zit een kaart in de PCMCIA-sleuf\n"); return 0; }
  out("LEEG de PCMCIA-sleuf is leeg\n");
  return 5;
}
static int parsever(const UBYTE *t, LONG len, ULONG want, ULONG *v, ULONG *r)
{
  LONG i;
  for (i = 0; i < len; i++) {
    if (t[i] >= '0' && t[i] <= '9' && (i == 0 || t[i - 1] == ' ')) {
      ULONG x = 0, y = 0; LONG j = i; int nd = 0;
      while (j < len && t[j] >= '0' && t[j] <= '9' && nd < 6) { x = x * 10 + (t[j] - '0'); j++; nd++; }
      if (j < len && t[j] == '.' && j + 1 < len && t[j + 1] >= '0' && t[j + 1] <= '9') {
        j++; nd = 0;
        while (j < len && t[j] >= '0' && t[j] <= '9' && nd < 6) { y = y * 10 + (t[j] - '0'); j++; nd++; }
        if (!want || x == want) { *v = x; *r = y; return 1; }
      }
    }
    if (!t[i] || t[i] == '\n' || t[i] == '\r') return 0;
  }
  return 0;
}
static int cmd_filever(char *path)
{
  BPTR fh, seg;
  ULONG v = 0, r = 0;
  int found = 0;
  LONG size, i;
  UBYTE *buf;
  fh = Open((STRPTR)path, MODE_OLDFILE);
  if (!fh) { out("GEEN %s: bestand niet gevonden\n", (ULONG)path); return 5; }
  Seek(fh, 0, OFFSET_END);
  size = Seek(fh, 0, OFFSET_BEGINNING);
  if (size > 0 && size <= 1048576 && (buf = AllocMem(size + 1, MEMF_ANY)) != NULL) {
    if (Read(fh, buf, size) == size) {
      for (i = 0; i + 5 <= size; i++)
        if (buf[i] == '$' && buf[i + 1] == 'V' && buf[i + 2] == 'E' && buf[i + 3] == 'R' && buf[i + 4] == ':') {
          if (parsever(buf + i + 5, size - i - 5 > 80 ? 80 : size - i - 5, 0, &v, &r)) found = 1;
          break;
        }
    }
    FreeMem(buf, size + 1);
  }
  Close(fh);
  if (!found && (seg = LoadSeg((STRPTR)path)) != 0) {
    BPTR s2;
    for (s2 = seg; s2 && !found; s2 = *(BPTR *)BADDR(s2)) {
      ULONG *sp = (ULONG *)BADDR(s2);
      UWORD *p = (UWORD *)(sp + 1);
      ULONG sz = sp[-1] - 8, k;
      for (k = 0; k + sizeof(struct Resident) <= sz; k += 2, p++) {
        struct Resident *rt = (struct Resident *)p;
        if (*p == RTC_MATCHWORD && rt->rt_MatchTag == rt) {
          v = rt->rt_Version; r = 0;
          if (rt->rt_IdString && TypeOfMem(rt->rt_IdString)) {
            ULONG vv, rr;
            if (parsever((UBYTE *)rt->rt_IdString, 80, v, &vv, &rr)) r = rr;
          }
          found = 1;
          break;
        }
      }
    }
    UnLoadSeg(seg);
  }
  if (!found) { out("GEEN %s: geen versie gevonden\n", (ULONG)path); return 5; }
  vnum = (v << 16) | (r & 0xFFFF);
  out("VERSIE %ld.%ld\n", v, r);
  return 0;
}

/* ------------------------------------------------------------------ PROFIEL / OSENV */
static int emu68(ULONG *prod)
{
  int found = 0;
  ExpansionBase = (struct ExpansionBase *)OpenLibrary((STRPTR)"expansion.library", 33);
  if (ExpansionBase) {
    struct ConfigDev *cd = FindConfigDev(NULL, EMU68_MANUF, -1);
    if (cd) { found = 1; if (prod) *prod = cd->cd_Rom.er_Product; }
    CloseLibrary((struct Library *)ExpansionBase); ExpansionBase = NULL;
  }
  if (!found && OpenResource((STRPTR)"devicetree.resource")) found = 2;
  return found;
}
static const char *cpuname(void)
{
  UWORD f = SysBase->AttnFlags;
  if (f & 0x80) return "68060";      /* AFF_68060 */
  if (f & AFF_68040) return "68040";
  if (f & AFF_68030) return "68030";
  if (f & AFF_68020) return "68020";
  if (f & AFF_68010) return "68010";
  return "68000";
}
static int cmd_profiel(void)
{
  struct GfxBase *gb = (struct GfxBase *)OpenLibrary((STRPTR)"graphics.library", 33);
  int aga = 0, e;
  ULONG prod = 0;
  const char *p;
  if (gb) { aga = (gb->ChipRevBits0 & GFXF_AA_ALICE) ? 1 : 0; CloseLibrary((struct Library *)gb); }
  CardResource = (struct Library *)OpenResource((STRPTR)CARDRESNAME);
  e = emu68(&prod);
  if (e && CardResource && !aga) p = "POWER600";
  else if (e) p = "POWERAMIGA";
  else if (CardResource && aga) p = "A1200";
  else if (CardResource) p = "A600";
  else p = "ONBEKEND";
  out("PROFIEL %s\n", (ULONG)p);
  out("CPU %s%s\n", (ULONG)cpuname(), (ULONG)((SysBase->AttnFlags & (AFF_68881 | AFF_68882 | AFF_FPU40)) ? " met FPU" : ""));
  out("KICKSTART %ld.%ld\n", (LONG)SysBase->LibNode.lib_Version, (LONG)SysBase->SoftVer);
  out("CHIPSET %s\n", (ULONG)(aga ? "AGA" : "OCS/ECS"));
  if (e == 1) out("EMU68 ja (Autoconfig-bord fabrikant 28019, product %ld)\n", prod);
  else if (e == 2) out("EMU68 ja (devicetree.resource)\n");
  else out("EMU68 nee\n");
  out("PCMCIA %s\n", (ULONG)(CardResource ? "ja (card.resource aanwezig)" : "nee (geen card.resource)"));
  setstr(p);
  return 0;
}
static int filehas(const char *path, const char *needle, LONG maxlen)
{
  BPTR fh = Open((STRPTR)path, MODE_OLDFILE);
  UBYTE *buf; LONG n, i, j, nl = slen(needle); int hit = 0;
  if (!fh) return -1;
  buf = AllocMem(maxlen, MEMF_ANY);
  if (!buf) { Close(fh); return -1; }
  n = Read(fh, buf, maxlen);
  Close(fh);
  for (i = 0; i + nl <= n && !hit; i++) {
    for (j = 0; j < nl; j++) if (up(buf[i + j]) != up(needle[j])) break;
    if (j == nl) hit = 1;
  }
  FreeMem(buf, maxlen);
  return hit;
}
static int cmd_osenv(void)
{
  UWORD ev = SysBase->LibNode.lib_Version;
  const char *e;
  if (filehas("S:Startup-Sequence", "CaffeineOS", 16384) == 1) e = "CAFFEINEOS";
  else if (ev >= 47) e = "AOS32";
  else if (ev >= 44) e = "AOS39";
  else if (ev >= 40) e = "AOS31";
  else e = "ONBEKEND";
  out("OSENV %s (Kickstart %ld.%ld)\n", (ULONG)e, (LONG)ev, (LONG)SysBase->SoftVer);
  setstr(e);
  return 0;
}

/* ------------------------------------------------------------------ volumes */
static BPTR volof(const char *path)
{
  BPTR l = Lock((STRPTR)path, SHARED_LOCK), v = 0;
  if (l) { v = ((struct FileLock *)BADDR(l))->fl_Volume; UnLock(l); }
  return v;
}
static void volname(BPTR v, char *s)
{
  s[0] = 0;
  if (v) {
    struct DosList *dl = (struct DosList *)BADDR(v);
    UBYTE *b = (UBYTE *)BADDR(dl->dol_Name);
    int i, l = b[0] > 60 ? 60 : b[0];
    for (i = 0; i < l; i++) s[i] = b[i + 1];
    s[l] = 0;
  }
}
static int cmd_volcheck(void)
{
  static const char *as[] = { "C:", "L:", "S:", "DEVS:", "LIBS:", NULL };
  BPTR sys = volof("SYS:");
  char vn[64];
  int i, bad = 0;
  volname(sys, vn);
  if (!sys) { out("FOUT SYS: niet gevonden\n"); setstr("SYS:"); return 10; }
  out("SYS: op volume %s\n", (ULONG)vn);
  for (i = 0; as[i]; i++) {
    BPTR v = volof(as[i]);
    volname(v, vn);
    if (v != sys) { out("AFWIJKEND %s op volume %s\n", (ULONG)as[i], (ULONG)(v ? vn : "(ontbreekt)")); if (!bad) setstr(as[i]); bad++; }
    else out("GOED %s op hetzelfde volume als SYS:\n", (ULONG)as[i]);
  }
  if (!bad) setstr("-");
  return bad ? 10 : 0;
}
static int cmd_samevol(char *path)
{
  BPTR sys = volof("SYS:"), v = volof(path);
  if (!v) { out("ONTBREEKT %s\n", (ULONG)path); return 20; }
  if (v == sys) { out("GOED %s staat op het SYS:-volume\n", (ULONG)path); return 0; }
  out("ANDER %s staat niet op het SYS:-volume\n", (ULONG)path);
  return 10;
}

/* ------------------------------------------------------------------ inventaris */
static void invline(BPTR o, const char *path)
{
  ULONG crc; LONG size; char h[9], buf[480];
  if (filecrc(path, &crc, &size)) { FPrintf(o, (STRPTR)"-------- -1 %s\n", (ULONG)path); return; }
  hex8(crc, h);
  (void)buf;
  FPrintf(o, (STRPTR)"%s %ld %s\n", (ULONG)h, size, (ULONG)path);
}
static int cmd_inv(char *outf, char **paths)
{
  BPTR o = Open((STRPTR)outf, MODE_NEWFILE);
  struct FileInfoBlock *fib = AllocDosObject(DOS_FIB, NULL);
  int n = 0;
  if (!o || !fib) { if (o) Close(o); if (fib) FreeDosObject(DOS_FIB, fib); out("FOUT %s niet te schrijven\n", (ULONG)outf); return 20; }
  FPrintf(o, (STRPTR)"# Sony-VAIO-CDROM inventaris (crc32 grootte pad)\n");
  for (; paths && *paths; paths++) {
    BPTR l = Lock((STRPTR)*paths, SHARED_LOCK);
    if (!l) { FPrintf(o, (STRPTR)"ONTBREEKT - %s\n", (ULONG)*paths); continue; }
    if (Examine(l, fib) && fib->fib_DirEntryType > 0) {
      while (ExNext(l, fib)) {
        char p[400]; int k = 0; char *s = *paths;
        if (fib->fib_DirEntryType > 0) continue;
        while (*s && k < 300) p[k++] = *s++;
        p[k] = 0;
        AddPart((STRPTR)p, (STRPTR)fib->fib_FileName, sizeof(p));
        invline(o, p); n++;
      }
    } else { invline(o, *paths); n++; }
    UnLock(l);
  }
  Close(o);
  FreeDosObject(DOS_FIB, fib);
  out("INV %ld bestanden naar %s\n", (LONG)n, (ULONG)outf);
  return 0;
}
/* leest een bestand in het geheugen; regels gescheiden door 0 */
static char *slurp(const char *f, LONG *len)
{
  BPTR fh = Open((STRPTR)f, MODE_OLDFILE); char *b; LONG n, i;
  if (!fh) return NULL;
  Seek(fh, 0, OFFSET_END); n = Seek(fh, 0, OFFSET_BEGINNING);
  if (n < 0 || n > 262144 || !(b = AllocMem(n + 2, MEMF_CLEAR))) { Close(fh); return NULL; }
  Read(fh, b, n); Close(fh);
  for (i = 0; i < n; i++) if (b[i] == '\n' || b[i] == '\r') b[i] = 0;
  *len = n;
  return b;
}
static int seq(const char *a, const char *b) { while (*a && up(*a) == up(*b)) { a++; b++; } return up(*a) == up(*b); }
static int inlist(const char *line, char *buf, LONG len, UBYTE *used)
{
  LONG i = 0;
  while (i < len) {
    char *s = buf + i; LONG l = slen(s);
    if (l && s[0] != '#' && !used[i] && seq(s, line)) { used[i] = 1; return 1; }
    i += l + 1;
  }
  return 0;
}
static int cmd_cmp(char *a, char *b)
{
  LONG la, lb, i; char *A = slurp(a, &la), *B; UBYTE *ua, *ub; int diff = 0;
  if (!A) { out("FOUT %s onleesbaar\n", (ULONG)a); return 20; }
  B = slurp(b, &lb);
  if (!B) { FreeMem(A, la + 2); out("FOUT %s onleesbaar\n", (ULONG)b); return 20; }
  ua = AllocMem(la + 2, MEMF_CLEAR); ub = AllocMem(lb + 2, MEMF_CLEAR);
  if (!ua || !ub) { diff = 20; goto weg; }
  for (i = 0; i < la; ) {
    char *s = A + i; LONG l = slen(s);
    if (l && s[0] != '#' && !inlist(s, B, lb, ub)) { out("ALLEEN-IN-1 %s\n", (ULONG)s); diff = 10; }
    i += l + 1;
  }
  for (i = 0; i < lb; ) {
    char *s = B + i; LONG l = slen(s);
    if (l && s[0] != '#' && !ub[i]) { out("ALLEEN-IN-2 %s\n", (ULONG)s); diff = 10; }
    i += l + 1;
  }
  if (!diff) out("GELIJK %s en %s\n", (ULONG)a, (ULONG)b);
weg:
  if (ua) FreeMem(ua, la + 2);
  if (ub) FreeMem(ub, lb + 2);
  FreeMem(A, la + 2); FreeMem(B, lb + 2);
  return diff;
}

/* ------------------------------------------------------------------ mountbestanden */
static int cmd_mountscan(char *dir, char *drv)
{
  BPTR l = Lock((STRPTR)dir, SHARED_LOCK);
  struct FileInfoBlock *fib = AllocDosObject(DOS_FIB, NULL);
  int n = 0;
  setstr("-");
  if (!l || !fib) { if (l) UnLock(l); if (fib) FreeDosObject(DOS_FIB, fib); out("GEEN map %s\n", (ULONG)dir); return 0; }
  if (Examine(l, fib) && fib->fib_DirEntryType > 0) {
    while (ExNext(l, fib)) {
      char p[400]; int k = 0; char *s = dir;
      if (fib->fib_DirEntryType > 0 || fib->fib_Size > 65536) continue;
      while (*s && k < 300) p[k++] = *s++;
      p[k] = 0;
      AddPart((STRPTR)p, (STRPTR)fib->fib_FileName, sizeof(p));
      if (filehas(p, drv, 65536) == 1) {
        char nm[110]; int m;
        for (m = 0; fib->fib_FileName[m] && m < 100; m++) nm[m] = fib->fib_FileName[m];
        nm[m] = 0;
        if (m > 5 && ieq(nm + m - 5, ".info", 6)) nm[m - 5] = 0;
        out("MOUNT %s noemt %s\n", (ULONG)p, (ULONG)drv);
        if (!n) setstr(nm);
        n++;
      }
    }
  }
  UnLock(l);
  FreeDosObject(DOS_FIB, fib);
  if (!n) out("GEEN mountbestand in %s noemt %s\n", (ULONG)dir, (ULONG)drv);
  return n ? 5 : 0;
}

int main(void)
{
  LONG a[A_N] = { 0 };
  struct RDArgs *rd = ReadArgs((STRPTR)tmpl, a, NULL);
  int rc = 20;
  if (!rd) { PrintFault(IoErr(), (STRPTR)"CDCheck"); return 20; }
  quiet = a[A_QUIET];
  crcinit();
  if (a[A_NAME]) rc = cmd_name((char *)a[A_NAME]);
  else if (a[A_MEM]) rc = cmd_mem();
  else if (a[A_SLOT]) rc = cmd_slot();
  else if (a[A_FILEVER]) rc = cmd_filever((char *)a[A_FILEVER]);
  else if (a[A_USES]) rc = cmd_uses((char *)a[A_USES]);
  else if (a[A_CRC]) rc = cmd_crc((char *)a[A_CRC], (char *)a[A_EXPECT]);
  else if (a[A_VERIFY]) rc = cmd_verify((char *)a[A_VERIFY], (char *)a[A_BASE], (char *)a[A_FOUTVAR]);
  else if (a[A_PROFIEL]) rc = cmd_profiel();
  else if (a[A_OSENV]) rc = cmd_osenv();
  else if (a[A_VOLCHECK]) rc = cmd_volcheck();
  else if (a[A_SAMEVOL]) rc = cmd_samevol((char *)a[A_SAMEVOL]);
  else if (a[A_INV]) rc = cmd_inv((char *)a[A_INV], (char **)a[A_PATHS]);
  else if (a[A_CMP] && a[A_TO]) rc = cmd_cmp((char *)a[A_CMP], (char *)a[A_TO]);
  else if (a[A_KS]) {
    char k[16]; int i = 15; ULONG n = SysBase->SoftVer;
    k[i] = 0;
    do { k[--i] = '0' + (n % 10); n /= 10; } while (n && i > 6);
    k[--i] = '.'; n = SysBase->LibNode.lib_Version;
    do { k[--i] = '0' + (n % 10); n /= 10; } while (n && i > 0);
    setstr(&k[i]); out("KICKSTART %s\n", (ULONG)&k[i]); rc = 0;
  }
  else if (a[A_MOUNTSCAN]) rc = cmd_mountscan((char *)a[A_MOUNTSCAN], a[A_DRIVER] ? (char *)a[A_DRIVER] : "pcmciacd.device");
  else out("Gebruik: zie de kop van CDCheck.c / Handleiding (NAME MEM SLOT FILEVER USES CRC VERIFY PROFIEL OSENV VOLCHECK SAMEVOL INV CMP MOUNTSCAN)\n");
  if (a[A_VAR]) {
    if (a[A_FILEVER]) {
      char v[12]; int i = 11; ULONG n = vnum;
      v[i] = 0;
      do { v[--i] = '0' + (n % 10); n /= 10; } while (n && i > 0);
      SetVar((STRPTR)a[A_VAR], (STRPTR)&v[i], -1, GVF_GLOBAL_ONLY);
    } else if (strset && !(a[A_CRC] && a[A_EXPECT])) {
      SetVar((STRPTR)a[A_VAR], (STRPTR)strres, -1, GVF_GLOBAL_ONLY);
    } else {
      char v[4];
      v[0] = rc >= 10 ? '0' + rc / 10 : '0' + rc; v[1] = rc >= 10 ? '0' + rc % 10 : 0; v[2] = 0;
      SetVar((STRPTR)a[A_VAR], (STRPTR)v, -1, GVF_GLOBAL_ONLY);
    }
    rc = 0;
  }
  FreeArgs(rd);
  return rc;
}
