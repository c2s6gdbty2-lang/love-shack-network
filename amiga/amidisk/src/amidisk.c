/* SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Erik Vermeer - Love Shack Network */
/* AmiDisk 1.0 - ADF-diskimages met een dubbelklik gebruiken. Love Shack Network, MIT.
 * Shell: AmiDisk [BESTAND] [CLI] [DRIVE=n] [WERKKOPIE] [UIT=n|ALLES] [LIJST] [ZOEK=tekst] [VOLGENDE=bestand] [INFO=bestand] [BOOTRAM=] [BOOTUAE=] [DIAGNOSE=bestand] */
#include "amidisk.h"
#include <dos/doshunks.h>
const char ver[] = "$VER: AmiDisk " VERSIE " (" DATUM ") Love Shack Network";
int engels; static char bron[4][40] = { "AmigaShare:", "RetroFiles:", "", "" };
static struct { int cache, werk, open; char lokaal[MAXPAD], ander[MAXPAD], werkmap[MAXPAD]; } inst;
static struct Screen *scr; static struct Window *win; static struct Gadget *glist, *gad[24]; static APTR vi; static struct Menu *menu; static struct MsgPort *poort, *apoort; static struct AppWindow *aw;
static struct List lijst, lege; static char pad[MAXPAD], zoek[80], status[200]; static int zoekmodus, klaar; static ULONG klikS, klikM; static int klikN = -1;
enum { G_LIJST = 1, G_PAD, G_OP, G_BRON, G_ZOEK, G_DRV, G_ERIN, G_OPEN, G_VORIGE, G_VOLGENDE, G_UIT, G_BOOT, G_INFO, G_STAT };
struct Regel { struct Node n; char map, naam[1]; };

/* ---------------------------------------------------------------- instellingen: ENV:AmiDisk/... */
static void var(const char *n, char *u, int l, const char *std) { char v[60]; sprintf(v, "AmiDisk/%s", n); if (GetVar(v, u, l, 0) <= 0) strcpy(u, std); }
static void laad_inst(void) {
  char t[40]; var("Taal", t, sizeof t, ""); if (t[0]) engels = !strcasecmp(t, "english"); else { BPTR l = Lock("PROGDIR:English", ACCESS_READ); engels = l != 0; if (l) UnLock(l); }
  var("Cache", t, sizeof t, "AUTO"); inst.cache = !strcasecmp(t, "UIT") ? 0 : !strcasecmp(t, "AAN") ? 2 : 1;
  var("OpenVenster", t, sizeof t, "JA"); inst.open = strcasecmp(t, "NEE") != 0;
  var("Lokaal", inst.lokaal, MAXPAD, ""); var("AnderProgramma", inst.ander, MAXPAD, "SYS:Utilities/MultiView"); var("Werkmap", inst.werkmap, MAXPAD, "SYS:AmiDisk-Werkkopie");
  var("Bron1", bron[0], 40, "AmigaShare:"); var("Bron2", bron[1], 40, "RetroFiles:");
}
static int is_adf(const char *n) { int l = strlen(n); return l > 4 && !strcasecmp(n + l - 4, ".adf"); }
static int volume_er(const char *v) { char n[40]; struct DosList *d; int r; strncpy(n, v, 39); n[39] = 0; if (strchr(n, ':')) *strchr(n, ':') = 0; d = LockDosList(LDF_VOLUMES | LDF_ASSIGNS | LDF_READ); r = FindDosEntry(d, n, LDF_VOLUMES | LDF_ASSIGNS) != NULL; UnLockDosList(LDF_VOLUMES | LDF_ASSIGNS | LDF_READ); return r; }
static const char *bron_retro(void) { return volume_er(bron[1]) ? bron[1] : volume_er("Retro:") ? "Retro:" : bron[1]; }
static int is_net(const char *p) { return !strncasecmp(p, "AmigaShare:", 11) || !strncasecmp(p, "RetroFiles:", 11) || !strncasecmp(p, "Retro:", 6); }

/* ---------------------------------------------------------------- lijst */
static void leeg(struct List *l) { struct Node *n; while ((n = RemHead(l))) free(n); }
static struct Regel *maak(const char *n, int map) { struct Regel *r = malloc(sizeof *r + strlen(n) + 8); if (!r) return NULL; r->map = map; strcpy(r->naam, n); if (map) strcat(r->naam, " /"); r->n.ln_Name = r->naam; return r; }
/* zoekresultaat: toon de bestandsnaam, bewaar het hele pad */
static struct Regel *maak_pad(const char *n) { struct Regel *r = maak(n, 0); if (r) r->n.ln_Name = FilePart(r->naam); return r; }
static void erbij(struct List *l, struct Regel *r) {      /* mappen eerst, dan op naam */
  struct Regel *p; if (!r) return;
  for (p = (struct Regel *)l->lh_TailPred; p->n.ln_Pred; p = (struct Regel *)p->n.ln_Pred) if (p->map > r->map || (p->map == r->map && strcasecmp(p->n.ln_Name, r->n.ln_Name) <= 0)) break;
  Insert(l, &r->n, p->n.ln_Pred ? &p->n : NULL);
}
static int lees_map(struct List *l, const char *p) {
  BPTR k; struct FileInfoBlock *f; int n = 0, schijf = !strncasecmp(p, "DA", 2) && p[3] == ':';
  leeg(l); if (!p[0]) return 0; if (!(k = lock_lang(p))) { zet_fout(T("%s is niet bereikbaar.", "%s is not available."), p); return -1; }
  if ((f = AllocDosObject(DOS_FIB, NULL))) { if (Examine(k, f) && f->fib_DirEntryType > 0) while (ExNext(k, f) && n < 3000) { int d = f->fib_DirEntryType > 0, ln = strlen(f->fib_FileName);
        if (f->fib_FileName[0] == '.') continue; if (ln > 5 && !strcasecmp(f->fib_FileName + ln - 5, ".info")) continue;
        if (d || is_adf(f->fib_FileName) || schijf || !is_net(p)) { erbij(l, maak(f->fib_FileName, d)); n++; } if (SetSignal(0, 0) & SIGBREAKF_CTRL_C) break; }
    FreeDosObject(DOS_FIB, f); }
  UnLock(k); return n;
}
static const char *stristr(const char *h, const char *n) { int l = strlen(n); for (; *h; h++) if (!strncasecmp(h, n, l)) return h; return NULL; }
static int past(const char *naam, const char *z) { char w[80], *p, *q; strcpy(w, z); for (p = w; *p;) { while (*p == ' ') p++; if (!*p) break; q = p; while (*q && *q != ' ') q++; if (*q) *q++ = 0; if (!stristr(naam, p)) return 0; p = q; } return 1; }
/* Bibliotheek.idx: een pad per regel, A: = AmigaShare, R: = RetroFiles */
static int zoek_index(struct List *l, const char *z) {
  static const char *w[] = { "AmigaShare:Install/LSN-AmiDisk/Bibliotheek.idx", "PROGDIR:Bibliotheek.idx", NULL }; BPTR f = 0; char r[MAXPAD], v[MAXPAD]; int i, n = 0; leeg(l);
  for (i = volume_er("AmigaShare:") ? 0 : 1; w[i] && !f; i++) f = Open((STRPTR)w[i], MODE_OLDFILE);
  if (f) { while (FGets(f, r, MAXPAD - 1) && n < 1000) { char *e = strchr(r, '\n'); if (e) *e = 0; if (r[1] != ':' || !past(r + 2, z)) continue; sprintf(v, "%s%s", r[0] == 'A' ? bron[0] : bron_retro(), r + 2); erbij(l, maak_pad(v)); n++; } Close(f); }
  if (inst.lokaal[0]) { struct List t; NewList(&t); if (lees_map(&t, inst.lokaal) > 0) { struct Regel *q; while ((q = (struct Regel *)RemHead(&t))) { if (!q->map && past(q->naam, z)) { strcpy(v, inst.lokaal); AddPart(v, q->naam, MAXPAD); erbij(l, maak_pad(v)); n++; } free(q); } } fout[0] = 0; }
  if (!f && !n) zet_fout(T("Geen bibliotheekindex gevonden.", "No library index found.")); return n;
}

/* ---------------------------------------------------------------- acties */
static void zeg(const char *f, ...) { va_list a; va_start(a, f); vsnprintf(status, sizeof status, f, a); va_end(a); if (win && gad[G_STAT]) GT_SetGadgetAttrs(gad[G_STAT], win, NULL, GTTX_Text, status, TAG_DONE); }
static int vraag(const char *tekst, const char *knoppen) { struct EasyStruct e = { sizeof e, 0, "AmiDisk", (STRPTR)tekst, (STRPTR)knoppen }; return EasyRequestArgs(win, &e, NULL, NULL); }
/* de gewone weg: origineel altijd beveiligd; van het netwerk zo nodig eerst naar RAM: */
static int koppel(const char *p, int d, int werk) {
  struct Info inf; static char doel[MAXPAD]; int r, ram = 0; const char *b = p; fout[0] = 0;
  if (!bekijk(p, &inf)) return 0; if (d < 0) d = vrije_drive(); if (d < 0) { zet_fout(T("Alle vier de drives zijn bezet. Werp eerst een schijf uit.", "All four drives are in use. Eject a disk first.")); return 0; }
  if (drv[d].er && !be_eruit(d, 0)) return 0;
  if (werk) { BPTR k; if (!(k = Lock(inst.werkmap, ACCESS_READ))) k = CreateDir(inst.werkmap); if (k) UnLock(k); strcpy(doel, inst.werkmap); AddPart(doel, FilePart((STRPTR)p), MAXPAD);
    if (strlen(FilePart(doel)) > 30) { char *q = FilePart(doel); memmove(q + 22, q + strlen(q) - 8, 9); }
    if (!bestaat(doel) && !kopieer(p, doel)) return 0; SetProtection(doel, 0); b = doel; }
  else if (is_net(p) && inst.cache) { if (inst.cache == 2 || AvailMem(MEMF_ANY) > 3000000 + (long)inf.grootte) {
      if (backend == B_LSNADF) ram = 1; else { BPTR k; if (!(k = Lock("RAM:AmiDisk", ACCESS_READ))) k = CreateDir("RAM:AmiDisk"); if (k) UnLock(k); sprintf(doel, "RAM:AmiDisk/%.90s", FilePart((STRPTR)p)); if (kopieer(p, doel)) b = doel; else fout[0] = 0; } } }
  r = be_erin(d, b, werk, ram); if (!r) { if (b != p && !werk) DeleteFile((STRPTR)b); return 0; }
  d = r - 1; drv[d].tijdelijk = b != p && !werk; if (inf.dos) wacht_volume(d, 60); else drv[d].volume[0] = 0; return d + 1;
}
static char herkomst[ND][MAXPAD];
static void meld_koppel(int d, const char *p) {
  struct Info inf; bekijk(p, &inf); strcpy(herkomst[d], p);
  if (inf.dos) zeg(T("%s: \"%s\" aangemeld%s", "%s: \"%s\" mounted%s"), drv[d].dev, drv[d].volume[0] ? drv[d].volume : inf.volume, drv[d].schrijf ? T(" (werkkopie, schrijfbaar)", " (working copy, writable)") : T(" (beveiligd)", " (read-only)"));
  else if (inf.boot) zeg(T("%s: geen AmigaDOS-schijf. Alleen te booten: kies Booten...", "%s: not an AmigaDOS disk. Boot only: choose Boot..."), drv[d].dev);
  else zeg(T("%s: gegevensschijf met eigen formaat; hoort bij schijf 1 van de set", "%s: data disk in its own format; belongs to disk 1 of the set"), drv[d].dev);
}

/* ---------------------------------------------------------------- venster */
static char dtxt[ND][56]; static STRPTR blabel[6]; static struct List dlijst; static struct Node dn[ND]; static int dkeus, bkeus;
static void toon_drives(void) {
  int i; be_kijk(); if (win) GT_SetGadgetAttrs(gad[G_DRV], win, NULL, GTLV_Labels, ~0, TAG_DONE); NewList(&dlijst);
  for (i = 0; i < ND; i++) { if (drv[i].unit < 0) sprintf(dtxt[i], T("%d  vrij", "%d  free"), i + 1); else if (!drv[i].er) sprintf(dtxt[i], T("%s: leeg", "%s: empty"), drv[i].dev); else sprintf(dtxt[i], "%s:%c%.26s", drv[i].dev, drv[i].schrijf ? '*' : ' ', drv[i].volume[0] ? drv[i].volume : (char *)FilePart(drv[i].image)); dn[i].ln_Name = dtxt[i]; AddTail(&dlijst, &dn[i]); }
  if (win) GT_SetGadgetAttrs(gad[G_DRV], win, NULL, GTLV_Labels, &dlijst, GTLV_Selected, dkeus, TAG_DONE);
}
static void toon_lijst(int n) {
  if (win) { GT_SetGadgetAttrs(gad[G_LIJST], win, NULL, GTLV_Labels, &lijst, GTLV_Top, 0, GTLV_Selected, ~0, TAG_DONE); GT_SetGadgetAttrs(gad[G_PAD], win, NULL, GTST_String, zoekmodus ? "" : pad, TAG_DONE); }
  klikN = -1; if (n < 0) zeg("%s", fout); else if (zoekmodus) zeg(T("%d gevonden voor \"%s\"", "%d found for \"%s\""), n, zoek); else zeg(T("%d onderdelen in %s", "%d items in %s"), n, pad);
}
static void naar(const char *p) { static char nw[MAXPAD]; int n; strcpy(nw, p); if (win) GT_SetGadgetAttrs(gad[G_LIJST], win, NULL, GTLV_Labels, ~0, TAG_DONE); SetWindowPointer(win, WA_BusyPointer, TRUE, TAG_DONE); fout[0] = 0; zoekmodus = 0; strcpy(pad, nw); { int b = !strncasecmp(pad, "DA", 2) && pad[3] == ':' ? 3 : !strncasecmp(pad, bron[0], strlen(bron[0])) ? 0 : !strncasecmp(pad, bron_retro(), strlen(bron_retro())) ? 1 : 2; if (b != bkeus) { bkeus = b; if (win) GT_SetGadgetAttrs(gad[G_BRON], win, NULL, GTCY_Active, bkeus, TAG_DONE); } } n = lees_map(&lijst, pad); SetWindowPointer(win, TAG_DONE); toon_lijst(n); }
static void doe_zoek(void) { int n; if (!zoek[0]) { naar(pad); return; } GT_SetGadgetAttrs(gad[G_LIJST], win, NULL, GTLV_Labels, ~0, TAG_DONE); SetWindowPointer(win, WA_BusyPointer, TRUE, TAG_DONE); fout[0] = 0; zoekmodus = 1; n = zoek_index(&lijst, zoek); SetWindowPointer(win, TAG_DONE); toon_lijst(n || !fout[0] ? n : -1); }
static void omhoog(void) { static char p[MAXPAD]; char *s; int n; if (zoekmodus) { naar(pad); return; } strcpy(p, pad); n = strlen(p); if (n && p[n - 1] == '/') p[n - 1] = 0; if ((s = strrchr(p, '/'))) *s = 0; else if ((s = strchr(p, ':'))) s[1] = 0; naar(p); }
static struct Regel *gekozen(void) { struct Node *n; int i = klikN; if (i < 0) return NULL; for (n = lijst.lh_Head; n->ln_Succ; n = n->ln_Succ) if (!i--) return (struct Regel *)n; return NULL; }
static int vol_pad(struct Regel *r, char *u) { if (!r) { zeg(T("Kies eerst een ADF in de lijst.", "Select an ADF in the list first.")); return 0; } if (zoekmodus) strcpy(u, r->naam); else { if (strlen(pad) + strlen(r->naam) + 3 > MAXPAD) return 0; strcpy(u, pad); AddPart(u, r->naam, MAXPAD); } if (r->map) u[strlen(u) - 2] = 0; return 1; }
static void toon_inhoud(int d) { char t[10]; if (!drv[d].er) { zeg(T("Deze drive is leeg.", "This drive is empty.")); return; } if (!drv[d].volume[0]) { zeg(T("Geen AmigaDOS-schijf: er is niets om te openen. Kies Booten...", "Not an AmigaDOS disk: nothing to open. Choose Boot...")); return; }
  sprintf(t, "%s:", drv[d].dev); if (is_v44() && inst.open) start_wb(t); naar(t); }
static void erin(const char *p, int d, int werk) { int r; zeg(T("Bezig: %s", "Working: %s"), FilePart((STRPTR)p)); if (win) SetWindowPointer(win, WA_BusyPointer, TRUE, TAG_DONE); r = koppel(p, d, werk); if (win) SetWindowPointer(win, TAG_DONE);
  if (!r) { zeg("%s", fout); if (win) DisplayBeep(scr); return; } dkeus = r - 1; if (win) toon_drives(); if (drv[dkeus].volume[0]) { if (win) toon_inhoud(dkeus); } meld_koppel(dkeus, p); }
/* de lijst links hoort bij drive d */
static int toont(int d) { return pad[0] && !zoekmodus && !strncasecmp(pad, drv[d].dev, strlen(drv[d].dev)); }
static void wis_lijst(void) { GT_SetGadgetAttrs(gad[G_LIJST], win, NULL, GTLV_Labels, ~0, TAG_DONE); leeg(&lijst); pad[0] = 0; toon_lijst(0); }
static void wissel(int stap) { static char u[MAXPAD]; int d = dkeus, t = 0; const char *h; if (!drv[d].er) { zeg(T("Deze drive is leeg.", "This drive is empty.")); return; } h = herkomst[d][0] ? herkomst[d] : drv[d].image;
  if (!volgende_disk(h, stap, u)) { zeg(T("Geen %s schijf gevonden naast %s", "No %s disk found next to %s"), stap > 0 ? T("volgende", "next") : T("vorige", "previous"), FilePart((STRPTR)h)); return; }
  t = !zoekmodus && (!pad[0] || toont(d)); if (!be_eruit(d, 1)) { zeg("%s", fout); return; }
  { int r = koppel(u, d, 0); if (!r) { static char m[sizeof(fout)]; strcpy(m, fout); if (t) wis_lijst(); toon_drives(); zeg("%s", m); return; } toon_drives();
    if (t) { if (drv[r - 1].volume[0]) { char w[10]; sprintf(w, "%s:", drv[r - 1].dev); naar(w); } else wis_lijst(); } meld_koppel(r - 1, u); } }
static void uit(int d) { fout[0] = 0; if (!drv[d].er) { zeg(T("Deze drive is leeg.", "This drive is empty.")); return; } if (toont(d)) wis_lijst();
  if (!be_eruit(d, 0)) { if (!in_gebruik(d) || vraag(T("Deze schijf is nog in gebruik.\nToch uitwerpen?", "This disk is still in use.\nEject anyway?"), T("Uitwerpen|Laat zitten", "Eject|Keep")) != 1 || !be_eruit(d, 1)) { zeg("%s", fout); return; } } herkomst[d][0] = 0; toon_drives(); zeg(T("Drive is leeg.", "Drive is empty.")); }
static void vg(int c) { zeg(T("Schrijven en controleren: cilinder %d van 80", "Writing and verifying: cylinder %d of 80"), c + 1); }
static int whd(void) { return bestaat("C:WHDLoad"); }
static void info_tekst(const char *p, char *u) { struct Info i; if (!bekijk(p, &i)) { strcpy(u, fout); return; }
  sprintf(u, T("%s\n\nNaam: %s\nSoort: %s\nOpstartbaar: %s\n\n%s", "%s\n\nName: %s\nType: %s\nBootable: %s\n\n%s"), FilePart((STRPTR)p), i.dos ? i.volume : "-", i.dos ? (i.ffs ? "AmigaDOS FFS" : "AmigaDOS OFS") : T("geen AmigaDOS", "not AmigaDOS"),
    !i.boot ? T("nee", "no") : i.eigenboot ? T("ja, met een eigen lader", "yes, with its own loader") : T("ja", "yes"),
    i.dos && !i.eigenboot ? T("Openen en starten vanaf Workbench is mogelijk.", "Can be opened and started from Workbench.") : !i.boot && !i.dos ? T("Gegevensschijf met een eigen formaat. Hoort bij een andere schijf\nvan de set en werkt alleen in een echte of nagebootste diskdrive:\nboot de eerste schijf met Booten...", "Data disk in its own format. It belongs to another disk of the set\nand only works in a real or emulated floppy drive:\nboot the first disk with Boot...") : i.dos ? T("Openen kan. Het programma zelf stuurt waarschijnlijk de\ndiskdrive rechtstreeks aan: gebruik daarvoor Booten...", "Can be opened. The program itself probably drives the\nfloppy hardware directly: use Boot... for that.") : T("Stuurt de diskdrive rechtstreeks aan. Aanmelden heeft geen zin;\ngebruik Booten... of een WHDLoad-versie.", "Drives the floppy hardware directly. Mounting is no use;\nuse Boot... or a WHDLoad version.")); }
static void booten(void) {
  static char p[MAXPAD]; struct Info i; int k, u = uae_aanwezig(); struct Regel *r = gekozen(); static char t[600];
  if (r && !r->map && is_adf(r->naam)) { if (!vol_pad(r, p)) return; } else if (drv[dkeus].er) strcpy(p, herkomst[dkeus][0] ? herkomst[dkeus] : drv[dkeus].image); else { zeg(T("Kies eerst een ADF in de lijst.", "Select an ADF in the list first.")); return; }
  fout[0] = 0; if (!bekijk(p, &i)) { zeg("%s", fout); return; } if (!i.boot) { zeg(T("Deze schijf heeft geen opstartblok.", "This disk has no boot block.")); return; }
  sprintf(t, T("%s booten\n\n%s%s%s\nDe Amiga start opnieuw. Bewaar eerst je werk.", "Boot %s\n\n%s%s%s\nThe Amiga will restart. Save your work first."), FilePart((STRPTR)p),
    u ? T("Diskdrive: de THEA1200 legt de schijf in DF0:, en de rest\nvan de set in DF1: tot DF3:. Werkt ook voor spellen die\nde drive rechtstreeks aansturen.\n", "Floppy drive: THEA1200 puts the disk in DF0:. Also works\nfor games that drive the floppy hardware directly.\n") : T("Diskette: overschrijft de diskette of het lege Gotek-image\nin DF0:. Werkt ook voor spellen met eigen lader.\n", "Floppy: overwrites the disk or blank Gotek image in DF0:.\nAlso works for games with their own loader.\n"),
    T("RAM-schijf: snel, maar alleen voor nette DOS-software.\n", "RAM disk: fast, but only for system-friendly software.\n"), i.eigenboot ? T("LET OP: deze schijf heeft een eigen lader; de RAM-schijf\nwerkt daarmee waarschijnlijk niet.\n", "NOTE: this disk has its own loader; the RAM disk will\nprobably not work.\n") : "");
  k = vraag(t, u ? T("Diskdrive|RAM-schijf|Stoppen", "Floppy drive|RAM disk|Cancel") : T("Diskette|RAM-schijf|Stoppen", "Floppy|RAM disk|Cancel"));
  if (k == 2) { zeg(T("RAM-schijf vullen...", "Filling RAM disk...")); if (boot_ram(p)) { Delay(50); ColdReboot(); } zeg("%s", fout); }
  else if (k == 1 && u) { zeg(T("Schijf in DF0: leggen...", "Putting disk in DF0:...")); if (!uae_disk(p)) zeg("%s", fout); else if (vraag(T("De schijf zit in DF0:.\nNu opnieuw starten?", "The disk is in DF0:.\nRestart now?"), T("Herstart|Later", "Restart|Later")) == 1) ColdReboot(); }
  else if (k == 1) { if (vraag(T("ALLES op de diskette in DF0: wordt gewist.\nZit de juiste diskette erin?", "EVERYTHING on the disk in DF0: will be erased.\nIs the right disk inserted?"), T("Wissen en schrijven|Stoppen", "Erase and write|Cancel")) != 1) return;
    if (!naar_diskette(p, 0, vg)) { zeg("%s", fout); DisplayBeep(scr); } else if (vraag(T("De diskette is geschreven en gecontroleerd.\nNu opnieuw starten?", "The disk was written and verified.\nRestart now?"), T("Herstart|Later", "Restart|Later")) == 1) ColdReboot(); else zeg(T("Diskette klaar.", "Disk ready.")); }
}
static void dubbel(struct Regel *r) { static char p[MAXPAD]; if (!vol_pad(r, p)) return; if (r->map) naar(p); else if (is_adf(p)) erin(p, -1, 0); else { fout[0] = 0; if (start_wb(p)) zeg(T("%s gestart", "%s started"), r->naam); else { zeg("%s", fout); DisplayBeep(scr); } } }

/* ---------------------------------------------------------------- diagnose */
static const char *cpu(void) { UWORD a = SysBase->AttnFlags; return a & 0x80 ? "68060" : a & AFF_68040 ? "68040" : a & AFF_68030 ? "68030" : a & AFF_68020 ? "68020" : a & AFF_68010 ? "68010" : "68000"; }
static const char *machine(void) { int aga = GfxBase && ((struct GfxBase *)GfxBase)->ChipRevBits0 & GFXF_AA_ALICE;
  if (uae_aanwezig()) return T("THEA1200 of emulator", "THEA1200 or emulator"); if (OpenResource("devicetree.resource") || FindResident("devicetree.resource")) return aga ? "A1200 PiStorm (Emu68)" : "A500/A600 PiStorm (Emu68)"; return aga ? "A1200/A4000" : OpenResource("card.resource") ? "A600" : "A500/A2000"; }
static void diagnose(BPTR f) {
  char p[60]; int i; struct Library *wb = OpenLibrary("version.library", 0); static char h[300], v[80];
  FPrintf(f, T("AmiDisk %s (%s) - diagnose\n\n", "AmiDisk %s (%s) - diagnostics\n\n"), (LONG)VERSIE, (LONG)DATUM);
  var("Machine", p, sizeof p, "-"); FPrintf(f, T("Machine        : %s (profiel %s)\n", "Machine        : %s (profile %s)\n"), (LONG)machine(), (LONG)p);
  FPrintf(f, T("Processor      : %s\n", "Processor      : %s\n"), (LONG)cpu()); FPrintf(f, "Kickstart      : %ld.%ld\n", SysBase->LibNode.lib_Version, *(UWORD *)((UBYTE *)SysBase + 34)); if (wb) { FPrintf(f, "Workbench      : %ld.%ld\n", wb->lib_Version, wb->lib_Revision); CloseLibrary(wb); }
  FPrintf(f, T("Geheugen vrij  : %ld KB chip, %ld KB fast\n", "Memory free    : %ld KB chip, %ld KB fast\n"), AvailMem(MEMF_CHIP) >> 10, AvailMem(MEMF_FAST) >> 10);
  FPrintf(f, T("Driver         : %s\n", "Driver         : %s\n"), (LONG)be_naam()); if (backend == B_GEEN) FPrintf(f, "                 %s\n", (LONG)fout);
  FPrintf(f, "AmigaShare     : %s\n", (LONG)(volume_er(bron[0]) ? T("aangemeld", "mounted") : T("niet aangemeld", "not mounted"))); FPrintf(f, "RetroFiles     : %s\n", (LONG)(volume_er(bron_retro()) ? T("aangemeld", "mounted") : T("niet aangemeld", "not mounted")));
  FPrintf(f, T("Booten via     : RAM-schijf (nette software), %s\n", "Boot via       : RAM disk (system-friendly), %s\n"), (LONG)(uae_aanwezig() ? T("diskdrive van de THEA1200", "THEA1200 floppy drive") : T("diskette of Gotek in DF0:", "floppy or Gotek in DF0:")));
  if (uae_aanwezig()) { if (uae_map(v, h)) FPrintf(f, T("Gedeelde map   : %s = %s\n", "Shared folder  : %s = %s\n"), (LONG)v, (LONG)h); else FPrintf(f, T("Gedeelde map   : geen\n", "Shared folder  : none\n")); }
  FPrintf(f, "WHDLoad        : %s\n", (LONG)(whd() ? T("aanwezig", "present") : T("niet gevonden", "not found")));
  FPrintf(f, "DefIcons       : %s\n", (LONG)(FindPort("DEFICONS") ? T("actief", "active") : T("niet actief", "not active"))); FPrintf(f, "DOpus 5        : %s\n", (LONG)(FindPort("DOPUS.1") ? T("actief", "active") : T("niet actief", "not active")));
  for (i = 0; i < ND; i++) if (drv[i].unit >= 0) FPrintf(f, "%s:           : %s %s\n", (LONG)drv[i].dev, (LONG)(drv[i].er ? (drv[i].volume[0] ? drv[i].volume : "(NDOS)") : T("leeg", "empty")), (LONG)drv[i].image);
}
static void toon_diag(void) { static char t[1600]; BPTR f = Open("T:AmiDisk-Diagnose.txt", MODE_NEWFILE); LONG n; be_kijk(); if (!f) { zeg(T("T: is niet schrijfbaar.", "T: is not writable.")); return; } diagnose(f); Close(f); if ((f = Open("T:AmiDisk-Diagnose.txt", MODE_OLDFILE))) { n = Read(f, t, sizeof t - 1); t[n > 0 ? n : 0] = 0; Close(f); { struct EasyStruct e = { sizeof e, 0, "AmiDisk", "%s", "OK" }; EasyRequest(win, &e, NULL, t); } } zeg("T:AmiDisk-Diagnose.txt"); }

/* ---------------------------------------------------------------- GUI */
static struct TextAttr topaz = { "topaz.font", 8, 0, FPF_ROMFONT };
static struct Gadget *mk(ULONG k, struct Gadget *g, int id, int x, int y, int w, int h, const char *t, int pl, ...) { struct NewGadget n; memset(&n, 0, sizeof n); n.ng_LeftEdge = x + scr->WBorLeft; n.ng_TopEdge = y + scr->WBorTop + scr->Font->ta_YSize + 1; n.ng_Width = w; n.ng_Height = h; n.ng_GadgetText = (STRPTR)t; n.ng_TextAttr = &topaz; n.ng_GadgetID = id; n.ng_Flags = pl; n.ng_VisualInfo = vi; { va_list a; va_start(a, pl); g = CreateGadgetA(k, g, &n, (struct TagItem *)a); va_end(a); } return gad[id] = g; }
static int venster(void) {
  struct Gadget *g; int h, lh, y; static struct NewMenu nm[20]; int m = 0;
  if (!(scr = LockPubScreen(NULL))) return 0; if (!(vi = GetVisualInfoA(scr, NULL))) return 0; h = scr->Height - scr->WBorTop - scr->Font->ta_YSize - 1 - scr->WBorBottom - 12; if (h > 300) h = 300; if (h < 172) h = 172; lh = h - 60;
  glist = NULL; g = CreateContext(&glist); blabel[0] = "AmigaShare"; blabel[1] = "RetroFiles"; blabel[2] = T("Lokaal", "Local"); blabel[3] = T("Drive", "Drive"); blabel[4] = NULL;
  g = mk(CYCLE_KIND, g, G_BRON, 4, 3, 110, 13, NULL, 0, GTCY_Labels, (ULONG)blabel, GTCY_Active, bkeus, TAG_DONE);
  g = mk(BUTTON_KIND, g, G_OP, 118, 3, 56, 13, T("Omhoog", "Parent"), PLACETEXT_IN, TAG_DONE);
  g = mk(STRING_KIND, g, G_PAD, 178, 3, 236, 13, NULL, 0, GTST_MaxChars, MAXPAD - 4, TAG_DONE);
  g = mk(STRING_KIND, g, G_ZOEK, 456, 3, 156, 13, T("Zoek", "Find"), PLACETEXT_LEFT, GTST_MaxChars, 70, TAG_DONE);
  g = mk(LISTVIEW_KIND, g, G_LIJST, 4, 19, 410, lh + 20, NULL, 0, GTLV_Labels, (ULONG)&lijst, GTLV_ShowSelected, 0, GTLV_ScrollWidth, 16, TAG_DONE);
  g = mk(LISTVIEW_KIND, g, G_DRV, 420, 19, 192, 44, NULL, 0, GTLV_Labels, (ULONG)&dlijst, GTLV_ShowSelected, 0, GTLV_Selected, dkeus, TAG_DONE);
  y = 66;
  g = mk(BUTTON_KIND, g, G_ERIN, 420, y, 94, 14, T("Aanmelden", "Mount"), PLACETEXT_IN, TAG_DONE); g = mk(BUTTON_KIND, g, G_UIT, 518, y, 94, 14, T("Uitwerpen", "Eject"), PLACETEXT_IN, TAG_DONE); y += 17;
  g = mk(BUTTON_KIND, g, G_OPEN, 420, y, 192, 14, T("Schijf openen", "Open disk"), PLACETEXT_IN, TAG_DONE); y += 17;
  g = mk(BUTTON_KIND, g, G_VORIGE, 420, y, 94, 14, T("Vorige", "Previous"), PLACETEXT_IN, TAG_DONE); g = mk(BUTTON_KIND, g, G_VOLGENDE, 518, y, 94, 14, T("Volgende", "Next"), PLACETEXT_IN, TAG_DONE); y += 17;
  g = mk(BUTTON_KIND, g, G_INFO, 420, y, 94, 14, "Info", PLACETEXT_IN, TAG_DONE); g = mk(BUTTON_KIND, g, G_BOOT, 518, y, 94, 14, T("Booten...", "Boot..."), PLACETEXT_IN, TAG_DONE);
  g = mk(TEXT_KIND, g, G_STAT, 4, h - 17, 608, 13, NULL, 0, GTTX_Border, TRUE, GTTX_Text, (ULONG)status, TAG_DONE);
  if (!g) return 0;
#define NM(t, l, k) nm[m].nm_Type = t; nm[m].nm_Label = (STRPTR)l; nm[m].nm_CommKey = k; nm[m].nm_UserData = (APTR)m; m++;
  NM(NM_TITLE, "AmiDisk", 0) NM(NM_ITEM, T("Over...", "About..."), 0) NM(NM_ITEM, T("Diagnose...", "Diagnostics..."), "D") NM(NM_ITEM, NM_BARLABEL, 0) NM(NM_ITEM, T("Stoppen", "Quit"), "Q")
  NM(NM_TITLE, T("Schijf", "Disk"), 0) NM(NM_ITEM, T("Als werkkopie aanmelden (schrijfbaar)", "Mount as working copy (writable)"), "W") NM(NM_ITEM, T("Hele set aanmelden", "Mount whole set"), "S") NM(NM_ITEM, T("Alles uitwerpen", "Eject all"), "E") NM(NM_END, 0, 0)
  menu = CreateMenusA(nm, NULL); if (menu) LayoutMenus(menu, vi, GTMN_NewLookMenus, TRUE, TAG_DONE);
  win = OpenWindowTags(NULL, WA_Title, "LSN AmiDisk " VERSIE, WA_PubScreen, scr, WA_Left, (scr->Width - 628) / 2 > 0 ? (scr->Width - 628) / 2 : 0, WA_Top, scr->Font->ta_YSize + 3, WA_InnerWidth, 616, WA_InnerHeight, h, WA_Gadgets, glist, WA_DragBar, TRUE, WA_DepthGadget, TRUE, WA_CloseGadget, TRUE, WA_Activate, TRUE, WA_SmartRefresh, TRUE, WA_AutoAdjust, TRUE, WA_NewLookMenus, TRUE,
    WA_IDCMP, IDCMP_CLOSEWINDOW | IDCMP_REFRESHWINDOW | IDCMP_MENUPICK | IDCMP_VANILLAKEY | LISTVIEWIDCMP | STRINGIDCMP | BUTTONIDCMP | CYCLEIDCMP | IDCMP_DISKINSERTED | IDCMP_DISKREMOVED, TAG_DONE);
  if (!win) return 0; if (menu) SetMenuStrip(win, menu); GT_RefreshWindow(win, NULL); if ((apoort = CreateMsgPort())) aw = AddAppWindowA(0, 0, win, apoort, NULL); return 1;
}
static void venster_weg(void) { if (aw) RemoveAppWindow(aw); if (apoort) { struct Message *m; while ((m = GetMsg(apoort))) ReplyMsg(m); DeleteMsgPort(apoort); } if (win) { ClearMenuStrip(win); CloseWindow(win); } win = NULL; if (menu) FreeMenus(menu); FreeGadgets(glist); if (vi) FreeVisualInfo(vi); if (scr) UnlockPubScreen(NULL, scr); }
static void hele_set(void) { static char p[MAXPAD], u[MAXPAD]; int k = 1; struct Regel *r = gekozen(); if (!vol_pad(r, p) || r->map) return; while (volgende_disk(p, -1, u)) strcpy(p, u); for (;;) { int d = koppel(p, -1, 0); if (!d) { zeg("%s", fout); break; } strcpy(herkomst[d - 1], p); toon_drives(); zeg(T("%d schijf/schijven aangemeld", "%d disk(s) mounted"), k++); if (!volgende_disk(p, 1, u)) break; strcpy(p, u); } }
static void kies_menu(int i) {
  static char p[MAXPAD]; int d;
  switch (i) { case 1: vraag(T("LSN AmiDisk " VERSIE "\n\nADF-schijven met een dubbelklik gebruiken.\nOriginelen worden nooit gewijzigd.\n\nLove Shack Network, MIT-licentie", "LSN AmiDisk " VERSIE "\n\nUse ADF disks with a double click.\nOriginals are never modified.\n\nLove Shack Network, MIT licence"), "OK"); break; case 2: toon_diag(); break; case 4: klaar = 1; break;
    case 6: { struct Regel *r = gekozen(); if (vol_pad(r, p) && !r->map) erin(p, -1, 1); break; } case 7: hele_set(); break; case 8: for (d = 0; d < ND; d++) if (drv[d].er) uit(d); break; }
}
static void bron_kies(void) { char t[8]; if (bkeus == 0) naar(bron[0]); else if (bkeus == 1) naar(bron_retro()); else if (bkeus == 2) naar(inst.lokaal[0] ? inst.lokaal : "SYS:"); else { if (!drv[dkeus].er) { zeg(T("Deze drive is leeg.", "This drive is empty.")); return; } sprintf(t, "%s:", drv[dkeus].dev); naar(t); } }
/* start vanuit Workbench, DOpus of een tweede exemplaar */
static void ontvang(const char *p) { if (is_adf(p)) erin(p, -1, 0); else { BPTR l = lock_lang(p); struct FileInfoBlock *f; int map = 0; if (l) { if ((f = AllocDosObject(DOS_FIB, NULL))) { if (Examine(l, f)) map = f->fib_DirEntryType > 0; FreeDosObject(DOS_FIB, f); } UnLock(l); } if (map) naar(p); else zeg(T("Geen ADF: %s", "Not an ADF: %s"), FilePart((STRPTR)p)); } }
static void wbarg_pad(struct WBArg *a, char *u) { if (!NameFromLock(a->wa_Lock, u, MAXPAD)) u[0] = 0; if (a->wa_Name && a->wa_Name[0]) AddPart(u, a->wa_Name, MAXPAD); }
/* de standaardiconen van Workbench starten AmiDisk voor elk bestand zonder eigen icoon: wat geen ADF is gaat door zoals voorheen */
static void doorgeven(const char *p) {
  static char c[MAXPAD + 220], w[160]; BPTR f = open_lang(p), n, m; ULONG k = 0; if (f) { Read(f, &k, 4); Close(f); }
  if (k == HUNK_HEADER) { sprintf(c, "\"%s\"", p); sprintf(w, "CON:0/20/640/160/%.60s/AUTO/CLOSE/WAIT", FilePart((STRPTR)p)); n = Open(w, MODE_OLDFILE); m = 0; }
  else { sprintf(c, "\"%s\" \"%s\"", inst.ander, p); n = Open("NIL:", MODE_OLDFILE); m = Open("NIL:", MODE_NEWFILE); }
  { char map[MAXPAD]; BPTR l, oud = 0; strcpy(map, p); *PathPart(map) = 0; if ((l = lock_lang(map))) oud = CurrentDir(l);
    if (SystemTags(c, SYS_Asynch, TRUE, SYS_Input, n, SYS_Output, m, NP_StackSize, 16384, TAG_DONE) == -1) { if (n) Close(n); if (m) Close(m); } if (l) { CurrentDir(oud); UnLock(l); } }
}
struct Bericht { struct Message m; char pad[MAXPAD]; };
static int naar_ander(const char *p) { struct Bericht b; struct MsgPort *r = CreateMsgPort(), *d; if (!r) return 0; memset(&b, 0, sizeof b); b.m.mn_ReplyPort = r; b.m.mn_Length = sizeof b; strcpy(b.pad, p); Forbid(); if ((d = FindPort("LSN-AMIDISK"))) PutMsg(d, &b.m); Permit(); if (d) { WaitPort(r); GetMsg(r); } DeleteMsgPort(r); return d != NULL; }
static void gui(const char *eerste) {
  struct IntuiMessage *m; static char p[MAXPAD]; ULONG s; struct Bericht *b; struct AppMessage *am; int i;
  Forbid(); if (!FindPort("LSN-AMIDISK") && (poort = CreateMsgPort())) { poort->mp_Node.ln_Name = "LSN-AMIDISK"; AddPort(poort); } Permit(); if (!poort) return;
  if (!venster()) { vraag(T("Het venster kan niet openen.\nEr is een scherm van minstens 640x200 nodig.", "Cannot open the window.\nA screen of at least 640x200 is required."), "OK"); goto weg; }
  toon_drives(); if (backend == B_GEEN) zeg("%s", fout); else if (eerste && eerste[0]) ontvang(eerste); else { bkeus = volume_er(bron[0]) ? 0 : volume_er(bron_retro()) ? 1 : 2; GT_SetGadgetAttrs(gad[G_BRON], win, NULL, GTCY_Active, bkeus, TAG_DONE); bron_kies(); if (bkeus == 2) zeg(T("Netwerk niet aangemeld: lokale bestanden.", "Network not mounted: local files.")); }
  while (!klaar) { s = Wait((1L << win->UserPort->mp_SigBit) | (1L << poort->mp_SigBit) | (apoort ? 1L << apoort->mp_SigBit : 0) | SIGBREAKF_CTRL_C); if (s & SIGBREAKF_CTRL_C) break; wb_lopend();
    while ((b = (struct Bericht *)GetMsg(poort))) { strcpy(p, b->pad); ReplyMsg(&b->m); WindowToFront(win); ActivateWindow(win); if (p[0]) ontvang(p); }
    while (apoort && (am = (struct AppMessage *)GetMsg(apoort))) { static char w[ND][MAXPAD]; int n = am->am_NumArgs > ND ? ND : am->am_NumArgs; for (i = 0; i < n; i++) wbarg_pad(&am->am_ArgList[i], w[i]); ReplyMsg((struct Message *)am); for (i = 0; i < n; i++) ontvang(w[i]); }
    while (!klaar && (m = GT_GetIMsg(win->UserPort))) { ULONG c = m->Class, sc = m->Seconds, mc = m->Micros; UWORD code = m->Code; struct Gadget *g = (struct Gadget *)m->IAddress; GT_ReplyIMsg(m);
      switch (c) { case IDCMP_CLOSEWINDOW: klaar = 1; break; case IDCMP_REFRESHWINDOW: GT_BeginRefresh(win); GT_EndRefresh(win, TRUE); break; case IDCMP_DISKINSERTED: case IDCMP_DISKREMOVED: toon_drives(); break;
        case IDCMP_MENUPICK: while (code != MENUNULL && !klaar) { struct MenuItem *it = ItemAddress(menu, code); if (!it) break; kies_menu((int)GTMENUITEM_USERDATA(it)); code = it->NextSelect; } break;
        case IDCMP_GADGETUP: switch (g->GadgetID) {
            case G_LIJST: if (code == klikN && DoubleClick(klikS, klikM, sc, mc)) { klikS = 0; dubbel(gekozen()); } else { struct Regel *r; klikN = code; klikS = sc; klikM = mc; if ((r = gekozen())) zeg("%s", r->naam); } break;
            case G_DRV: if (code == dkeus && DoubleClick(klikS, klikM, sc, mc)) toon_inhoud(dkeus); else { dkeus = code; if (drv[dkeus].er) zeg("%s: %s", drv[dkeus].dev, herkomst[dkeus][0] ? herkomst[dkeus] : drv[dkeus].image); } klikS = sc; klikM = mc; break;
            case G_PAD: naar(((struct StringInfo *)g->SpecialInfo)->Buffer); break; case G_ZOEK: strcpy(zoek, ((struct StringInfo *)g->SpecialInfo)->Buffer); doe_zoek(); break;
            case G_OP: omhoog(); break; case G_BRON: bkeus = code; bron_kies(); break;
            case G_ERIN: { struct Regel *r = gekozen(); if (vol_pad(r, p)) { if (r->map) naar(p); else erin(p, -1, 0); } break; }
            case G_OPEN: toon_inhoud(dkeus); break; case G_UIT: uit(dkeus); break; case G_VORIGE: wissel(-1); break; case G_VOLGENDE: wissel(1); break; case G_BOOT: booten(); break;
            case G_INFO: { struct Regel *r = gekozen(); static char t[700]; if (r && !r->map && is_adf(r->naam)) vol_pad(r, p); else if (drv[dkeus].er) strcpy(p, herkomst[dkeus][0] ? herkomst[dkeus] : drv[dkeus].image); else { zeg(T("Kies eerst een ADF in de lijst.", "Select an ADF in the list first.")); break; } info_tekst(p, t); { struct EasyStruct e = { sizeof e, 0, "AmiDisk", "%s", "OK" }; EasyRequest(win, &e, NULL, t); } break; } } break; } } }
  if (wb_lopend()) { for (i = 0; i < 10 && wb_lopend(); i++) Delay(10); while (wb_lopend()) { if (vraag(T("Er draait nog een programma dat AmiDisk startte.\nSluit dat eerst.", "A program started by AmiDisk is still running.\nClose it first."), T("Opnieuw|Venster open laten", "Retry|Keep open")) != 1) { klaar = 0; break; } } }
weg: venster_weg(); { struct Message *q; Forbid(); while ((q = GetMsg(poort))) ReplyMsg(q); RemPort(poort); Permit(); DeleteMsgPort(poort); poort = NULL; }
}

/* ---------------------------------------------------------------- Shell */
#define TPL "BESTAND=FILE,CLI/S,DRIVE/K/N,WERKKOPIE=RW/S,UIT=EJECT/K,LIJST=LIST/S,ZOEK=SEARCH/K,VOLGENDE=NEXT/K,INFO/K,BOOTRAM/K,BOOTUAE/K,DISKETTE=WRITEFLOPPY/K,JA=YES/S,DIAGNOSE=DIAG/K,START=RUN/K"
static void druk_lijst(void) { int i; be_kijk(); for (i = 0; i < ND; i++) if (drv[i].unit >= 0) Printf("%s: %s %s %s\n", (LONG)drv[i].dev, (LONG)(!drv[i].er ? T("LEEG", "EMPTY") : drv[i].schrijf ? "RW" : "RO"), (LONG)(drv[i].er && drv[i].volume[0] ? drv[i].volume : "-"), (LONG)drv[i].image); }
static int shell(void) {
  LONG a[15]; struct RDArgs *r; int rc = 0, d; static char u[MAXPAD]; memset(a, 0, sizeof a); if (!(r = ReadArgs(TPL, a, NULL))) { PrintFault(IoErr(), "AmiDisk"); return 20; } fout[0] = 0;
#define FOUTMELDING { Printf(T("FOUT: %s\n", "ERROR: %s\n"), (LONG)fout); rc = 10; }
  if (a[6]) { struct Node *n; int k = zoek_index(&lijst, (char *)a[6]); for (n = lijst.lh_Head; n->ln_Succ; n = n->ln_Succ) Printf("%s\n", (LONG)((struct Regel *)n)->naam); Printf(T("%ld gevonden\n", "%ld found\n"), k); }
  else if (a[7]) { if (volgende_disk((char *)a[7], 1, u)) Printf("%s\n", (LONG)u); else { Printf(T("geen volgende\n", "no next disk\n")); rc = 5; } }
  else if (a[8]) { static char t[700]; info_tekst((char *)a[8], t); Printf("%s\n", (LONG)t); }
  else if (a[13]) { BPTR f = Open((STRPTR)a[13], MODE_NEWFILE); if (f) { diagnose(f); Close(f); } else rc = 20; }
  else if (backend == B_GEEN && (a[1] || a[4] || a[5])) FOUTMELDING
  else if (a[4]) { be_kijk(); for (d = 0; d < ND; d++) if (drv[d].unit >= 0 && drv[d].er && (!strcasecmp((char *)a[4], "ALLES") || !strcasecmp((char *)a[4], "ALL") || !strncasecmp((char *)a[4], drv[d].dev, strlen(drv[d].dev)))) if (!be_eruit(d, a[12])) FOUTMELDING druk_lijst(); }
  else if (a[14]) { if (!start_wb((char *)a[14])) FOUTMELDING else { while (wb_lopend()) Delay(10); } }
  else if (a[9] || a[10] || a[11]) { if (!a[12]) { Printf(T("Voeg JA toe om dit echt te doen.\n", "Add YES to really do this.\n")); rc = 5; } else if (a[9]) { if (boot_ram((char *)a[9])) { Printf("OK\n"); Flush(Output()); if (!a[1]) { Delay(50); ColdReboot(); } } else FOUTMELDING } else if (a[10]) { if (uae_disk((char *)a[10])) { Printf("OK\n"); Delay(50); ColdReboot(); } FOUTMELDING } else { if (naar_diskette((char *)a[11], 0, NULL)) Printf("OK\n"); else FOUTMELDING } }
  else if (a[1] && a[0]) { d = koppel((char *)a[0], a[2] ? *(LONG *)a[2] : -1, a[3]); if (!d) FOUTMELDING else druk_lijst(); }
  else if (a[5]) druk_lijst(); else { if (a[0]) { BPTR l = Lock((STRPTR)a[0], ACCESS_READ); if (!l || !NameFromLock(l, u, MAXPAD)) strcpy(u, (char *)a[0]); if (l) UnLock(l); } if (!naar_ander(u)) gui(u); }
  FreeArgs(r); return rc;
}
int main(int argc, char **argv) {
  int rc = 0, i; struct Process *me = (struct Process *)FindTask(NULL); APTR ow = me->pr_WindowPtr; NewList(&lijst); NewList(&lege); NewList(&dlijst); laad_inst(); me->pr_WindowPtr = (APTR)-1; be_start();
  if (argc) rc = shell(); else { struct WBStartup *w = (struct WBStartup *)argv; static char p[MAXPAD]; int adf = 0;
    for (i = 1; i < w->sm_NumArgs; i++) { wbarg_pad(&w->sm_ArgList[i], p); if (is_adf(p) || !w->sm_ArgList[i].wa_Name[0]) { adf++; if (!naar_ander(p)) gui(p); } else doorgeven(p); }
    if (w->sm_NumArgs < 2) { if (!naar_ander("")) gui(""); } (void)adf; }
  be_stop(); leeg(&lijst); me->pr_WindowPtr = ow; return rc;
}
