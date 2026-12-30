/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Erik Vermeer - Love Shack Network */
/* setup.c - Installeer / Verwijderen voor AmiDisk. Alles wat gewijzigd wordt staat in ENVARC:AmiDisk en is terug te draaien. MIT.
 * Vanuit Workbench: het icoon Installeer of Verwijderen. Shell: Setup [VERWIJDER] [JA] [DOEL=map] [MACHINE=naam] [GEENWB] [GEENDOPUS] */
#include "amidisk.h"
const char ver[] = "$VER: AmiDisk-Setup " VERSIE " (" DATUM ") Love Shack Network";
int engels; static int stil, geenwb, geendopus; static char doel[200] = "SYS:LSN-AmiDisk", machine[40], logt[3000];
static void zeg(const char *f, ...) { char b[400]; int n; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); if (Output()) Printf("%s\n", (LONG)b); n = strlen(logt); if (n + strlen(b) + 2 < sizeof logt) { strcat(logt, b); strcat(logt, "\n"); } }
static int vraag(const char *t, const char *k) { struct EasyStruct e = { sizeof e, 0, "LSN AmiDisk", "%s", (STRPTR)k }; if (stil) return 1; return EasyRequest(NULL, &e, NULL, (LONG)t); }
static int er(const char *p) { BPTR l = Lock((STRPTR)p, ACCESS_READ); if (l) UnLock(l); return l != 0; }
static int map(const char *p) { BPTR l; if (er(p)) return 1; if ((l = CreateDir((STRPTR)p))) UnLock(l); return l != 0; }
static int kop(const char *a, const char *b) { BPTR f, g; static UBYTE buf[8192]; LONG n; int ok = 0; if ((f = Open((STRPTR)a, MODE_OLDFILE))) { if ((g = Open((STRPTR)b, MODE_NEWFILE))) { ok = 1; while ((n = Read(f, buf, sizeof buf)) > 0) if (Write(g, buf, n) != n) ok = 0; if (n < 0) ok = 0; Close(g); if (!ok) DeleteFile((STRPTR)b); } Close(f); } return ok; }
static ULONG som(const char *p) { BPTR f = Open((STRPTR)p, MODE_OLDFILE); static UBYTE b[4096]; ULONG s = 5381; LONG n, i; if (!f) return 0; while ((n = Read(f, b, sizeof b)) > 0) for (i = 0; i < n; i++) s = s * 33 + b[i]; Close(f); return s; }
static int schrijf(const char *p, const void *d, int n) { BPTR f = Open((STRPTR)p, MODE_NEWFILE); int ok; if (!f) return 0; ok = Write(f, (APTR)d, n) == n; Close(f); return ok; }
static int inst(const char *naam, const char *w) { char p[80]; int ok; sprintf(p, "ENVARC:AmiDisk/%s", naam); ok = schrijf(p, w, strlen(w)); sprintf(p, "ENV:AmiDisk/%s", naam); return schrijf(p, w, strlen(w)) && ok; }
static int lees(const char *naam, char *u, int l) { char p[80]; BPTR f; LONG n = 0; u[0] = 0; sprintf(p, "ENVARC:AmiDisk/%s", naam); if ((f = Open(p, MODE_OLDFILE))) { n = Read(f, u, l - 1); Close(f); } if (n < 0) n = 0; u[n] = 0; while (n && u[n - 1] == '\n') u[--n] = 0; return n > 0; }
static const char *wat[] = { "AmiDisk", "AmiDisk.info", "lsnadf.device", "Bibliotheek.idx", "Handleiding", "Handleiding.info", "Manual", "Manual.info", "English", "Verwijderen", "Verwijderen.info", NULL };

static const char *raad_machine(void) {
  int aga = ((struct GfxBase *)GfxBase)->ChipRevBits0 & GFXF_AA_ALICE, card = OpenResource("card.resource") != NULL, cpu = SysBase->AttnFlags;
  if (OpenResource("uae.resource")) return "THEA1200"; if (OpenResource("devicetree.resource")) return aga ? "PowerAmiga" : card ? "Power600" : "Power500";
  if (aga) return "A1200-TF1230"; if (card) return "A600-Furia"; return cpu & AFF_68020 ? "A500-TF536" : "A500-ChickenLips";
}
static void profiel(void) {      /* Machines/<naam>.prefs: SLEUTEL=waarde */
  char p[80], r[120], *g; BPTR f; sprintf(p, "PROGDIR:Machines/%s.prefs", machine); if (!(f = Open(p, MODE_OLDFILE))) return;
  while (FGets(f, r, sizeof r)) { if ((g = strchr(r, '\n'))) *g = 0; if (r[0] == ';' || r[0] == '#' || !(g = strchr(r, '='))) continue; *g++ = 0; inst(r, g); } Close(f);
}
static int icoon(const char *van, const char *naar, const char *tool) { struct DiskObject *o = GetDiskObject((STRPTR)van); char *oud; int ok; if (!o) return 0; oud = o->do_DefaultTool; o->do_DefaultTool = (STRPTR)tool; o->do_CurrentX = o->do_CurrentY = NO_ICON_POSITION; ok = PutDiskObject((STRPTR)naar, o); o->do_DefaultTool = oud; FreeDiskObject(o); return ok; }
/* Alleen als het systeem geen deficons.prefs heeft. Opbouw: project > (adf, tool); 1 = een niveau dieper, 2 = een niveau omhoog.
 * 1.0 zette tool naast project; dan noemt DefIcons elk bestand tool en werkt de dubbelklik op een ADF niet. */
static void deficons_prefs(void) { static const UBYTE d[] = { 0,0,3,0xF3, 0,0,0,0, 0,0,0,1, 0,0,0,0, 0,0,0,0, 0,0,0,10, 0,0,3,0xEA, 0,0,0,10,
    'p','r','o','j','e','c','t',0, 0, 1,'a','d','f',0, 5,'#','?','.','a','d','f',0, 0, 't','o','o','l',0, 1,0,0,4,0,0,3,0xF3, 0, 2,0, 0, 0,0,3,0xF2 }; typedef char d_klopt[sizeof d == 76 ? 1 : -1];
  if (schrijf("ENVARC:deficons.prefs", d, sizeof d) && schrijf("ENV:deficons.prefs", d, sizeof d)) inst("Gezet_prefs", "1"); }
/* Heeft het systeem een eigen deficons.prefs zonder .adf (CaffeineOS bijvoorbeeld), dan komt er precies een regel bij, vooraan onder project.
 * Alleen bij de bekende opbouw; anders blijft het bestand zoals het is. Het origineel gaat naar ENVARC:AmiDisk/deficons.oud. */
#define DP "ENVARC:deficons.prefs"
#define DPMAX 16384
static const UBYTE adfregel[13] = { 'a','d','f',0, 5,'#','?','.','a','d','f',0, 0 };
static ULONG lang(const UBYTE *p) { return (ULONG)p[0] << 24 | (ULONG)p[1] << 16 | (ULONG)p[2] << 8 | p[3]; }
static void zet(UBYTE *p, ULONG v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
static LONG laad(const char *p, UBYTE *b) { BPTR f = Open((STRPTR)p, MODE_OLDFILE); LONG n; if (!f) return 0; n = Read(f, b, DPMAX); Close(f); return n < 0 || n >= DPMAX - 16 ? 0 : n; }
static int bekend(const UBYTE *b, LONG n) { return n >= 48 && !(n & 3) && lang(b) == 0x3F3 && !lang(b + 4) && lang(b + 8) == 1 && !lang(b + 12) && !lang(b + 16) && lang(b + 20) == lang(b + 28) && lang(b + 24) == 0x3EA && n == 36 + 4 * (LONG)lang(b + 28) && lang(b + n - 4) == 0x3F2 && !memcmp(b + 32, "project\0\0\1", 10); }
static int kent_adf(const UBYTE *b, LONG n) { LONG i; for (i = 32; i + 3 <= n; i++) if (!strncasecmp((const char *)b + i, "adf", 3)) return 1; return 0; }
static LONG met_adf(UBYTE *b, LONG n) { LONG c = n - 36, d = (c + 13 + 3) & ~3; memmove(b + 42 + 13, b + 42, c - 10); memcpy(b + 42, adfregel, 13); memset(b + 32 + c + 13, 0, d - c - 13); zet(b + 20, d / 4); zet(b + 28, d / 4); zet(b + 32 + d, 0x3F2); return 36 + d; }
static int deficons_adf(void) {          /* 1 = DefIcons kent .adf */
  static UBYTE b[DPMAX]; LONG n; char v[8];
  if (!er(DP)) { deficons_prefs(); return er(DP); }
  n = laad(DP, b); if (n == 84 && lees("Gezet_prefs", v, sizeof v)) { deficons_prefs(); return 1; }        /* het foute bestand van 1.0 */
  if (n && kent_adf(b, n)) return 1;
  if (!bekend(b, n) || !kop(DP, "ENVARC:AmiDisk/deficons.oud")) return 0;
  n = met_adf(b, n); if (!schrijf(DP, b, n)) { kop("ENVARC:AmiDisk/deficons.oud", DP); return 0; }
  inst("Gezet_adfregel", "1"); schrijf("ENV:deficons.prefs", b, n); return 1;
}
static void deficons_terug(void) {      /* onze regel weer weg; is het bestand verder ongewijzigd, dan komt het origineel letterlijk terug */
  static UBYTE b[DPMAX], o[DPMAX]; LONG n = laad(DP, b), m = laad("ENVARC:AmiDisk/deficons.oud", o), c, d;
  if (!n) return;
  if (bekend(o, m) && met_adf(o, m) == n && !memcmp(b, o, n)) { kop("ENVARC:AmiDisk/deficons.oud", DP); kop(DP, "ENV:deficons.prefs"); return; }
  if (!bekend(b, n) || memcmp(b + 42, adfregel, 13)) return;
  c = n - 36 - 13; d = (c + 3) & ~3; memmove(b + 42, b + 55, c - 10); memset(b + 32 + c, 0, d - c); zet(b + 20, d / 4); zet(b + 28, d / 4); zet(b + 32 + d, 0x3F2);
  if (schrijf(DP, b, 36 + d)) schrijf("ENV:deficons.prefs", b, 36 + d);
}
static int van_ons(const char *icoonpad) { struct DiskObject *o = GetDiskObject((STRPTR)icoonpad); int r = 0; if (o) { r = o->do_DefaultTool && strstr(o->do_DefaultTool, "AmiDisk") != NULL; FreeDiskObject(o); } return r; }
static void workbench(const char *prog) {
  int di = FindPort("DEFICONS") != NULL, k = 1;
  map("ENVARC:Sys");
  if (er("ENVARC:Sys/def_adf.info") && !er("ENVARC:AmiDisk/def_adf.info") && !van_ons("ENVARC:Sys/def_adf")) { kop("ENVARC:Sys/def_adf.info", "ENVARC:AmiDisk/def_adf.info"); }
  if (icoon("PROGDIR:Iconen/def_adf", "ENVARC:Sys/def_adf", prog) && icoon("PROGDIR:Iconen/def_adf", "ENV:Sys/def_adf", prog)) inst("Gezet_adf", "1");
  if (di || IconBase->lib_Version >= 44) k = !er("C:DefIcons") && !di ? 1 : deficons_adf();
  if (di) zeg(k ? T("  Workbench: dubbelklik op ADF (via DefIcons)", "  Workbench: double click on ADF (through DefIcons)") : T("  Workbench: DefIcons kent .adf niet; open ADF's via AmiDisk", "  Workbench: DefIcons does not know .adf; open ADFs through AmiDisk"));
  if (di) return;
  /* Workbench 2.x/3.1: AmiDisk-Klik geeft ADF's een virtueel icoon */
  if (IconBase->lib_Version < 44) { if (kop("PROGDIR:AmiDisk-Klik", "SYS:WBStartup/AmiDisk-Klik") && kop("PROGDIR:Iconen/AmiDisk-Klik.info", "SYS:WBStartup/AmiDisk-Klik.info") && icoon("PROGDIR:Iconen/def_adf", "ENVARC:AmiDisk/adf", prog) && icoon("PROGDIR:Iconen/def_adf", "ENV:AmiDisk/adf", prog)) { BPTR n = Open("NIL:", MODE_OLDFILE), m = Open("NIL:", MODE_NEWFILE); inst("Gezet_klik", "1");
      if (FindPort("AMIDISK-KLIK") || SystemTags("SYS:WBStartup/AmiDisk-Klik", SYS_Asynch, TRUE, SYS_Input, n, SYS_Output, m, TAG_DONE) == -1) { Close(n); Close(m); } zeg(T("  Workbench: dubbelklik op ADF (AmiDisk-Klik in WBStartup)", "  Workbench: double click on ADF (AmiDisk-Klik in WBStartup)")); } return; }
  /* AmigaOS 3.5+: DefIcons hoort bij het systeem maar staat vaak uit */
  if (!er("C:DefIcons")) { zeg(T("  Workbench: geen DefIcons; open ADF's via AmiDisk of DOpus", "  Workbench: no DefIcons; open ADFs through AmiDisk or DOpus")); return; }
  if (kop("PROGDIR:Iconen/AmiDisk-DefIcons.info", "SYS:WBStartup/AmiDisk-DefIcons.info") && schrijf("SYS:WBStartup/AmiDisk-DefIcons", "C:DefIcons >NIL:\n", 17)) { inst("Gezet_deficons", "1"); { BPTR n = Open("NIL:", MODE_OLDFILE), m = Open("NIL:", MODE_NEWFILE); if (SystemTags("C:DefIcons", SYS_Asynch, TRUE, SYS_Input, n, SYS_Output, m, TAG_DONE) == -1) { Close(n); Close(m); } } zeg(k ? T("  Workbench: dubbelklik op ADF (DefIcons ingeschakeld in WBStartup)", "  Workbench: double click on ADF (DefIcons enabled in WBStartup)") : T("  Workbench: DefIcons kent .adf niet; open ADF's via AmiDisk", "  Workbench: DefIcons does not know .adf; open ADFs through AmiDisk")); }
}
static void be32(UBYTE *p, ULONG v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
static int dopus_map(char *u) { static const char *w[] = { "DOpus5:Filetypes", "SYS:DOpus5/Filetypes", "SYS:Opus5/Filetypes", "Work:DOpus5/Filetypes", "SYS:Programs/DOpus5/Filetypes", NULL }; int i; for (i = 0; w[i]; i++) { if (i == 0) { struct DosList *d = LockDosList(LDF_ASSIGNS | LDF_VOLUMES | LDF_READ); d = FindDosEntry(d, "DOpus5", LDF_ASSIGNS | LDF_VOLUMES); UnLockDosList(LDF_ASSIGNS | LDF_VOLUMES | LDF_READ); if (!d) continue; } if (er(w[i])) { strcpy(u, w[i]); return 1; } } return 0; }
static void dopus(const char *prog) {
  static UBYTE b[600]; UBYTE *p = b + 12; char cmd[260], d[120]; int n, k;
  if (!dopus_map(d)) { zeg(T("  Directory Opus 5: niet gevonden", "  Directory Opus 5: not found")); return; } memset(b, 0, sizeof b);
  memcpy(b, "FORM", 4); memcpy(b + 8, "OPUS", 4);
  memcpy(p, "TYPE", 4); n = 46; strcpy(p + 8, "ADF diskimage (AmiDisk)"); strcpy(p + 8 + 33, "ADF"); p[8 + n] = 2; memcpy(p + 8 + n + 1, "#?.adf", 6); p[8 + n + 7] = 0xFF; n += 8 + 18; be32(p + 4, n); p += 8 + n + (n & 1);
  sprintf(cmd, "Run <NIL: >NIL: \"%s\" {f}", prog); k = strlen(cmd) + 1; memcpy(p, "FUNC", 4); n = 20 + 2 + k + 2; be32(p + 4, n); be32(p + 12, 4); p[20] = p[21] = 0xFF; p[25] = 2; memcpy(p + 8 + 22, cmd, k); p[8 + 22 + k + 1] = 1; p += 8 + n + (n & 1);
  be32(b + 4, p - b - 8); strcpy(cmd, d); AddPart(cmd, "LSN_ADF", sizeof cmd); if (schrijf(cmd, b, p - b)) { inst("DOpus", cmd); zeg(T("  Directory Opus 5: dubbelklik op ADF (na herstart van DOpus)", "  Directory Opus 5: double click on ADF (after restarting DOpus)")); } else zeg(T("  Directory Opus 5: bestandstype kon niet geschreven worden", "  Directory Opus 5: could not write the filetype"));
}
static int installeer(void) {
  char p[240], q[240], prog[240]; int i, nieuw; ULONG s; struct Library *w;
  zeg(T("LSN AmiDisk %s installeren", "Installing LSN AmiDisk %s"), VERSIE); if (!(w = OpenLibrary("intuition.library", 37))) return 20; CloseLibrary(w);
  if (!er("PROGDIR:AmiDisk") || !er("PROGDIR:lsnadf.device")) { zeg(T("FOUT: het pakket is onvolledig. Er is niets gewijzigd.", "ERROR: the package is incomplete. Nothing was changed.")); return 20; }
  if (!machine[0]) { strcpy(machine, raad_machine()); sprintf(p, T("AmiDisk installeren in\n%s\n\nHerkende machine: %s\n\nOriginele ADF-bestanden worden nooit gewijzigd.\nVerwijderen kan altijd en zet alles terug.", "Install AmiDisk in\n%s\n\nDetected machine: %s\n\nOriginal ADF files are never modified.\nYou can always uninstall; that restores everything."), doel, machine); if (!vraag(p, T("Installeren|Stoppen", "Install|Cancel"))) { zeg(T("Gestopt, niets gewijzigd.", "Cancelled, nothing changed.")); return 5; } }
  nieuw = !er(doel); if (!map(doel)) { zeg(T("FOUT: kan %s niet maken.", "ERROR: cannot create %s."), doel); return 20; }
  for (i = 0; wat[i]; i++) { sprintf(p, "PROGDIR:%s", wat[i]); strcpy(q, doel); AddPart(q, (STRPTR)wat[i], sizeof q); if (!er(p)) continue; s = som(p);
    if (!kop(p, q) || som(q) != s) { zeg(T("FOUT bij %s; de installatie wordt teruggedraaid.", "ERROR at %s; rolling back."), wat[i]); if (nieuw) { while (i >= 0) { strcpy(q, doel); AddPart(q, (STRPTR)wat[i--], sizeof q); DeleteFile(q); } DeleteFile(doel); } return 20; } }
  sprintf(p, "%s.info", doel); if (!er(p)) kop("PROGDIR:Iconen/Lade.info", p);
  zeg(T("  programma: %s (gecontroleerd)", "  program: %s (verified)"), doel); map("ENVARC:AmiDisk"); map("ENV:AmiDisk"); inst("Doel", doel); inst("Machine", machine); if (engels) inst("Taal", "english"); profiel(); zeg(T("  machineprofiel: %s", "  machine profile: %s"), machine);
  strcpy(prog, doel); AddPart(prog, "AmiDisk", sizeof prog); if (!geenwb) workbench(prog); if (!geendopus) dopus(prog);
  zeg(T("KLAAR. Dubbelklik op een ADF-bestand of op AmiDisk.", "DONE. Double-click an ADF file or AmiDisk.")); return 0;
}
static void weg(const char *p) { SetProtection((STRPTR)p, 0); DeleteFile((STRPTR)p); }
static void weg_env(const char *n) { char p[80]; sprintf(p, "ENVARC:AmiDisk/%s", n); weg(p); sprintf(p, "ENV:AmiDisk/%s", n); weg(p); }
static int verwijder(void) {
  char p[240], v[240]; int i; static const char *e[] = { "Doel", "Machine", "Taal", "Cache", "OpenVenster", "Lokaal", "AnderProgramma", "Werkmap", "Bron1", "Bron2", "Driver", "HostMap", "DOpus", "Gezet_adf", "Gezet_klik", "Gezet_deficons", "Gezet_prefs", "Gezet_adfregel", "deficons.oud", "def_adf.info", "adf.info", NULL };
  if (!lees("Doel", doel, sizeof doel)) { zeg(T("AmiDisk is hier niet geinstalleerd.", "AmiDisk is not installed here.")); vraag(T("AmiDisk is hier niet geinstalleerd.", "AmiDisk is not installed here."), "OK"); return 5; }
  { struct MsgPort *m; Forbid(); m = FindPort("LSN-AMIDISK"); Permit(); if (m) { zeg(T("Sluit eerst AmiDisk.", "Close AmiDisk first.")); vraag(T("Sluit eerst AmiDisk.", "Close AmiDisk first."), "OK"); return 5; } }
  sprintf(p, T("AmiDisk verwijderen uit\n%s\nen de Workbench- en DOpus-instellingen terugzetten?\n\nADF-bestanden en werkkopieen blijven staan.", "Remove AmiDisk from\n%s\nand restore the Workbench and DOpus settings?\n\nADF files and working copies are kept."), doel); if (!vraag(p, T("Verwijderen|Stoppen", "Remove|Cancel"))) return 5;
  if (lees("Gezet_adf", v, sizeof v) && van_ons("ENVARC:Sys/def_adf")) { weg("ENV:Sys/def_adf.info"); weg("ENVARC:Sys/def_adf.info"); if (er("ENVARC:AmiDisk/def_adf.info") && !van_ons("ENVARC:AmiDisk/def_adf")) { kop("ENVARC:AmiDisk/def_adf.info", "ENVARC:Sys/def_adf.info"); kop("ENVARC:AmiDisk/def_adf.info", "ENV:Sys/def_adf.info"); } }
  if (lees("Gezet_deficons", v, sizeof v)) { struct MsgPort *m; Forbid(); if ((m = FindPort("DEFICONS"))) Signal(m->mp_SigTask, SIGBREAKF_CTRL_C); Permit(); weg("SYS:WBStartup/AmiDisk-DefIcons"); weg("SYS:WBStartup/AmiDisk-DefIcons.info"); }
  if (lees("Gezet_prefs", v, sizeof v)) { static UBYTE b[DPMAX]; LONG n = laad(DP, b); if (n == 76 || n == 84) { weg("ENVARC:deficons.prefs"); weg("ENV:deficons.prefs"); } }       /* later zelf aangepast: laten staan */
  if (lees("Gezet_adfregel", v, sizeof v)) deficons_terug();
  if (lees("Gezet_klik", v, sizeof v)) { struct MsgPort *m; Forbid(); if ((m = FindPort("AMIDISK-KLIK"))) Signal(m->mp_SigTask, SIGBREAKF_CTRL_C); Permit(); if (m) Delay(150); weg("SYS:WBStartup/AmiDisk-Klik"); weg("SYS:WBStartup/AmiDisk-Klik.info"); }
  if (lees("DOpus", v, sizeof v)) weg(v);
  for (i = 0; e[i]; i++) weg_env(e[i]); DeleteFile("ENVARC:AmiDisk"); DeleteFile("ENV:AmiDisk");
  for (i = 0; wat[i]; i++) { strcpy(p, doel); AddPart(p, (STRPTR)wat[i], sizeof p); weg(p); } 
  { /* de eigen lade is pas vrij als dit programma klaar is: een klein script ruimt die even later op, en alleen als hij leeg is */
    static char c[900]; BPTR n = Open("NIL:", MODE_OLDFILE), m = Open("NIL:", MODE_NEWFILE), l = Lock("SYS:", ACCESS_READ), oud = l ? CurrentDir(l) : 0;
    sprintf(c, "FailAt 30\nWait 3\nIF EXISTS SYS:WBStartup/AmiDisk-DefIcons\n  Delete SYS:WBStartup/AmiDisk-DefIcons QUIET FORCE\nEndIF\nDelete \"%s\" QUIET\nIF NOT EXISTS \"%s\"\n  Delete \"%s.info\" QUIET FORCE\nEndIF\nDelete ENV:AmiDisk ENVARC:AmiDisk QUIET\nDelete T:AmiDisk-weg QUIET\n", doel, doel, doel);
    if (schrijf("T:AmiDisk-weg", c, strlen(c)) && SystemTags("Execute T:AmiDisk-weg", SYS_Asynch, TRUE, SYS_Input, n, SYS_Output, m, TAG_DONE) != -1) ; else { Close(n); Close(m); } if (l) { CurrentDir(oud); UnLock(l); } }
  zeg(T("AmiDisk is verwijderd; alles staat over een paar tellen zoals ervoor.", "AmiDisk has been removed; in a few seconds everything is as before.")); return 0;
}
int main(int argc, char **argv) {
  int rc, del = 0; LONG a[7]; char t[40]; struct Process *me = (struct Process *)FindTask(NULL); APTR ow = me->pr_WindowPtr; me->pr_WindowPtr = (APTR)-1;   /* geen 'plaats volume'-vragen */
  if (GetVar("AmiDisk/Taal", t, sizeof t, 0) > 0) engels = !strcasecmp(t, "english"); if (er("PROGDIR:English")) engels = 1;
  if (argc) { struct RDArgs *r; memset(a, 0, sizeof a); if (!(r = ReadArgs("VERWIJDER=UNINSTALL/S,JA=YES/S,DOEL=TO/K,MACHINE/K,GEENWB=NOWB/S,GEENDOPUS=NODOPUS/S", a, NULL))) { PrintFault(IoErr(), "Setup"); return 20; } del = a[0]; stil = a[1]; if (a[2]) strcpy(doel, (char *)a[2]); if (a[3]) strcpy(machine, (char *)a[3]); geenwb = a[4]; geendopus = a[5]; FreeArgs(r); }
  else { struct WBStartup *w = (struct WBStartup *)argv; const char *n = w->sm_ArgList[w->sm_NumArgs > 1 ? 1 : 0].wa_Name; del = !strncasecmp(n, "Verwijder", 9) || !strncasecmp(n, "Uninstall", 9); }
  { char n[60]; if (argc && GetProgramName(n, sizeof n) && !strncasecmp(FilePart(n), "Verwijder", 9)) del = 1; }
  rc = del ? verwijder() : installeer(); if (!argc && logt[0]) vraag(logt, "OK"); me->pr_WindowPtr = ow; return rc;
}
