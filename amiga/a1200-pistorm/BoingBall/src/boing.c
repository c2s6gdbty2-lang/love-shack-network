/* boing.c - PowerAmiga Boing Ball 2026
 * Native AmigaOS 3.x-programma (68020+/FPU, Emu68 68040), RTG via Picasso96 of CyberGraphX.
 * PowerAmiga - The Love Shack Network - Revival of the fittest - 1984-2026
 */
#include <exec/execbase.h>
#include <exec/memory.h>
#include <dos/dos.h>
#include <dos/rdargs.h>
#include <intuition/intuition.h>
#include <devices/timer.h>
#include <workbench/startup.h>
#include <workbench/workbench.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/intuition.h>
#include <proto/graphics.h>
#include <proto/timer.h>
#include <proto/icon.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include "anim.h"

#define VERSION "1.0"
static const char vstring[] __attribute__((used)) =
    "$VER: BoingBall " VERSION " (06.12.2026) PowerAmiga - The Love Shack Network";

extern struct ExecBase *SysBase;
extern struct WBStartup *_WBenchMsg;
struct Device *TimerBase;
struct Library *IconBase;

void *mem_alloc(u32 n) { return AllocVec(n, MEMF_ANY | MEMF_CLEAR); }
void mem_free(void *p) { FreeVec(p); }

static Anim A;
static Display D;
static struct MsgPort *tport;
static struct timerequest *treq;
static double efreq;
static BPTR logfh;
static int from_wb;

static void say(const char *fmt, ...)
{
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    if (!from_wb) { fputs(buf, stdout); fflush(stdout); }
    if (logfh) FPuts(logfh, (CONST_STRPTR)buf);
}

static double now(void)
{
    struct EClockVal ev;
    ReadEClock(&ev);
    return ((double)ev.ev_hi * 4294967296.0 + (double)ev.ev_lo) / efreq;
}

static void wait_us(ULONG us)
{
    treq->tr_node.io_Command = TR_ADDREQUEST;
    treq->tr_time.tv_secs = us / 1000000;
    treq->tr_time.tv_micro = us % 1000000;
    DoIO((struct IORequest *)treq);
}

/* voortgangsbalk tijdens het berekenen van de achtergrond */
static void progress(int pct)
{
    struct RastPort *rp;
    int w, x0, y0;
    if (!D.win) return;
    rp = D.win->RPort;
    w = D.W / 3; x0 = D.ox + (D.W - w) / 2; y0 = D.oy + D.H / 2;
    SetAPen(rp, D.scr ? 1 : 2);
    if (pct == 0) {
        SetAPen(rp, D.scr ? 2 : 1);
        RectFill(rp, x0 - 2, y0 - 2, x0 + w + 1, y0 + 9);
        SetAPen(rp, D.scr ? 1 : 2);
        Move(rp, x0, y0 - 8);
        Text(rp, (CONST_STRPTR)"Scene wordt berekend op de 68k ...", 34);
    }
    RectFill(rp, x0, y0, x0 + w * pct / 100, y0 + 7);
}

static Rect hud_rect;
static char hudtxt[128];
static void hud_draw(void)
{
    struct RastPort *rp = D.win->RPort;
    int n = strlen(hudtxt);
    SetAPen(rp, D.scr ? 1 : 2); SetBPen(rp, D.scr ? 2 : 1);
    SetDrMd(rp, JAM2);
    Move(rp, D.ox + 6, D.oy + 4 + rp->TxBaseline);
    Text(rp, (CONST_STRPTR)hudtxt, n);
    hud_rect.x0 = 0; hud_rect.y0 = 0;
    hud_rect.x1 = 6 + TextLength(rp, (CONST_STRPTR)hudtxt, n) + 2;
    hud_rect.y1 = 4 + rp->TxHeight + 1;
}

static int tt_num(struct DiskObject *dob, const char *k, int def)
{
    char *v = (char *)FindToolType((CONST_STRPTR *)dob->do_ToolTypes, (CONST_STRPTR)k);
    return v ? atoi(v) : def;
}
static int tt_flag(struct DiskObject *dob, const char *k)
{
    return FindToolType((CONST_STRPTR *)dob->do_ToolTypes, (CONST_STRPTR)k) != 0;
}

enum { A_WIDTH, A_HEIGHT, A_WINDOW, A_NOSOUND, A_FPS, A_BENCH, A_SIZE, A_MODEID, A_MODES, A_CGX,
       A_NOREFL, A_NOSHADOW, A_HUD, A_LOG, A_N };
#define TEMPLATE "WIDTH/N,HEIGHT/N,WINDOW/S,NOSOUND/S,FPS/N,BENCH/N,SIZE/N,MODEID/K,MODES/S,CGX/S," \
                 "NOREFL/S,NOSHADOW/S,HUD/S,LOG/K"

int main(int argc, char **argv)
{
    LONG arg[A_N];
    struct RDArgs *rda = 0;
    int W = 1920, H = 1080, window = 0, sound = 1, fps = 60, bench = 0, size = 0, cgx = 0, hud = 0;
    int norefl = 0, noshadow = 0, rc = RETURN_FAIL, i;
    unsigned long modeid = 0;
    char err[200], logname[256] = "";
    double t_start, t_last, t_scene, t_ball, sum_r = 0, sum_b = 0, sum_f = 0, max_f = 0, min_f = 1e9, t_end;
    double t_hud = 0, win_t0;
    unsigned long frames = 0, hitches = 0, pix = 0, win_frames = 0, statskip = 0;
    int paused = 0, quit = 0, skipstat = 0;
    double t_paused = 0;
    (void)argc; (void)argv;

    memset(arg, 0, sizeof(arg));
    from_wb = _WBenchMsg != 0;
    if (!from_wb) {
        rda = ReadArgs((CONST_STRPTR)TEMPLATE, arg, 0);
        if (!rda) { PrintFault(IoErr(), (CONST_STRPTR)"BoingBall"); return RETURN_FAIL; }
        if (arg[A_WIDTH]) W = *(LONG *)arg[A_WIDTH];
        if (arg[A_HEIGHT]) H = *(LONG *)arg[A_HEIGHT];
        window = arg[A_WINDOW] != 0;
        sound = !arg[A_NOSOUND];
        if (arg[A_FPS]) fps = *(LONG *)arg[A_FPS];
        if (arg[A_BENCH]) bench = *(LONG *)arg[A_BENCH];
        if (arg[A_SIZE]) size = *(LONG *)arg[A_SIZE];
        if (arg[A_MODEID]) modeid = strtoul((char *)arg[A_MODEID], 0, 0);
        cgx = arg[A_CGX] != 0; hud = arg[A_HUD] != 0;
        norefl = arg[A_NOREFL] != 0; noshadow = arg[A_NOSHADOW] != 0;
        if (arg[A_LOG]) { strncpy(logname, (char *)arg[A_LOG], sizeof(logname) - 1); }
        if (arg[A_MODES]) { disp_list_modes(); FreeArgs(rda); return RETURN_OK; }
    } else {
        IconBase = OpenLibrary((CONST_STRPTR)"icon.library", 37);
        if (IconBase) {
            struct WBArg *wa = &_WBenchMsg->sm_ArgList[_WBenchMsg->sm_NumArgs - 1];
            BPTR old = CurrentDir(wa->wa_Lock);
            struct DiskObject *dob = GetDiskObject((CONST_STRPTR)wa->wa_Name);
            if (dob) {
                char *v;
                W = tt_num(dob, "WIDTH", W); H = tt_num(dob, "HEIGHT", H);
                window = tt_flag(dob, "WINDOW"); sound = !tt_flag(dob, "NOSOUND");
                fps = tt_num(dob, "FPS", fps); size = tt_num(dob, "SIZE", 0);
                cgx = tt_flag(dob, "CGX"); hud = tt_flag(dob, "HUD");
                norefl = tt_flag(dob, "NOREFL"); noshadow = tt_flag(dob, "NOSHADOW");
                bench = tt_num(dob, "BENCH", 0);
                if ((v = (char *)FindToolType((CONST_STRPTR *)dob->do_ToolTypes, (CONST_STRPTR)"MODEID")))
                    modeid = strtoul(v, 0, 0);
                if ((v = (char *)FindToolType((CONST_STRPTR *)dob->do_ToolTypes, (CONST_STRPTR)"LOG")))
                    strncpy(logname, v, sizeof(logname) - 1);
                FreeDiskObject(dob);
            }
            CurrentDir(old);
        }
    }
    if (logname[0]) {
        logfh = Open((CONST_STRPTR)logname, MODE_READWRITE);
        if (logfh) Seek(logfh, 0, OFFSET_END);
    }

    say("PowerAmiga Boing Ball 2026 v%s - The Love Shack Network - Revival of the fittest - 1984-2026\n", VERSION);
    if (!(SysBase->AttnFlags & (AFF_68881 | AFF_68882 | AFF_FPU40))) {
        say("FOUT: een FPU is vereist (68881/68882/68040/68060 of Emu68).\n");
        goto out;
    }
    if (W < 320) W = 320; if (H < 200) H = 200; if (W > 4096) W = 4096;
    if (window && !arg[A_WIDTH] && !(from_wb && W != 1920)) { W = 960; H = 540; }

    tport = CreateMsgPort();
    treq = tport ? (struct timerequest *)CreateIORequest(tport, sizeof(struct timerequest)) : 0;
    if (!treq || OpenDevice((CONST_STRPTR)TIMERNAME, UNIT_MICROHZ, (struct IORequest *)treq, 0)) {
        if (treq) { DeleteIORequest((struct IORequest *)treq); treq = 0; }
        say("FOUT: timer.device niet beschikbaar.\n");
        goto out;
    }
    TimerBase = treq->tr_node.io_Device;
    { struct EClockVal ev; efreq = (double)ReadEClock(&ev); }

    if (!disp_open(&D, W, H, window, modeid, cgx, err, sizeof(err))) {
        say("FOUT: %s\n", err);
        if (from_wb) {
            struct EasyStruct es = { sizeof(struct EasyStruct), 0, (UBYTE *)"PowerAmiga Boing Ball",
                                     (UBYTE *)"%s", (UBYTE *)"OK" };
            EasyRequest(0, &es, 0, (ULONG)err);
        }
        goto out;
    }
    W = D.W; H = D.H;
    say("Weergave: %s, %s %dx%d, %d bit, mode 0x%08lx\n", window ? "venster" : "volledig scherm",
        D.path, W, H, D.depth, (unsigned long)D.modeid);

    t_start = now();
    progress(0);
    {
        int ok = anim_init(&A, W, H, size, progress);
        t_scene = now() - t_start;
        if (!ok) { say("FOUT: onvoldoende geheugen of initialisatie mislukt (%dx%d).\n", W, H); goto out; }
    }
    t_ball = 0;
    A.refl_off = norefl; A.shadows_off = noshadow;
    say("Scene + bal berekend in %.0f ms (achtergrond %dx%d, bal R=%d, tabellen %dx%d)\n",
        t_scene * 1000, W, H, (int)A.R, A.ball.D, A.ball.D);
    if (sound) {
        if (!snd_init()) { say("Let op: audio.device niet beschikbaar - verder zonder geluid.\n"); sound = 0; }
    }
    {
        Rect full = { 0, 0, W, H };
        disp_blit(&D, &A.work, full);
    }

    anim_clock = now;
    A.t_shade = A.t_restore = A.t_shadow = A.t_refl = A.t_ball = 0;
    t_last = now();
    win_t0 = t_last;
    t_start = t_last;
    while (!quit) {
        double tf0 = now(), dt = tf0 - t_last, t1, t2, t3;
        struct IntuiMessage *im;
        t_last = tf0;
        while ((im = (struct IntuiMessage *)GetMsg(D.win->UserPort))) {
            ULONG cl = im->Class; UWORD code = im->Code;
            if (cl == IDCMP_REFRESHWINDOW) {
                Rect full = { 0, 0, W, H };
                BeginRefresh(D.win);
                disp_blit(&D, &A.work, full);
                EndRefresh(D.win, TRUE);
            }
            ReplyMsg((struct Message *)im);
            if (cl == IDCMP_CLOSEWINDOW) quit = 1;
            if (cl == IDCMP_VANILLAKEY) {
                if (code == 27 || code == 'q' || code == 'Q') quit = 1;
                else if (code == 's' || code == 'S') { sound = !sound; if (sound && !snd_is_open() && !snd_init()) sound = 0; }
                else if (code == 'f' || code == 'F') {
                    hud = !hud;
                    if (!hud) disp_blit(&D, &A.work, hud_rect);
                }
                else if (code == ' ') paused = !paused;
                else if (code == 'r' || code == 'R') A.refl_off = !A.refl_off;
            }
        }
        if (SetSignal(0, 0) & SIGBREAKF_CTRL_C) { SetSignal(0, SIGBREAKF_CTRL_C); quit = 1; }
        if (quit) break;
        if (paused) { wait_us(20000); t_last = now(); t_paused += t_last - tf0; skipstat = 1; continue; }

        anim_step(&A, (float)dt);
        if (sound && (A.events & EV_FLOOR)) snd_play(A.pan, 64);
        else if (sound && (A.events & EV_WALL)) snd_play(A.pan, 34);
        t1 = now();
        anim_render(&A);
        t2 = now();
        for (i = 0; i < A.ndirty; i++) disp_blit(&D, &A.work, A.dirty[i]);
        t3 = now();
        if (hud) {
            int over = 0;
            for (i = 0; i < A.ndirty; i++) over |= rect_overlap(A.dirty[i], hud_rect);
            if (t3 - t_hud > 0.5) {
                double el = t3 - win_t0;
                snprintf(hudtxt, sizeof(hudtxt), "%5.1f fps  render %4.1f ms  blit %4.1f ms  %s %dx%d  ",
                         el > 0 ? (frames - win_frames) / el : 0.0, (t2 - t1) * 1000, (t3 - t2) * 1000, D.path, W, H);
                win_t0 = t3; win_frames = frames; t_hud = t3;
                over = 1;
            }
            if (over) hud_draw();
        }
        frames++;
        if (frames > 1 && !skipstat) {
            sum_r += t2 - t1; sum_b += t3 - t2; sum_f += dt; pix += A.pixels;
            if (dt > max_f) max_f = dt;
            if (dt < min_f) min_f = dt;
            if (dt > 1.5 / (fps > 0 ? fps : 60)) hitches++;
        }
        if (skipstat) { skipstat = 0; statskip++; }
        if (bench && now() - t_start - t_paused >= bench) break;
        if (fps > 0) {
            double next = tf0 + 1.0 / fps, r = next - now();
            if (r > 0.0005) wait_us((ULONG)(r * 1e6));
        }
    }
    t_end = now();
    if (frames > 1) {
        double n = frames - 1 - statskip, run = t_end - t_start - t_paused;
        if (n < 1) n = 1;
        say("Resultaat: %lu frames in %.2f s = %.1f fps gemiddeld (doel %d%s)%s\n", frames, run,
            frames / run, fps, fps ? "" : " = onbegrensd", t_paused > 0 ? ", pauzetijd niet meegeteld" : "");
        say("  frametijd gem %.2f ms, min %.2f ms, max %.2f ms, haperingen (>1,5x) %lu\n",
            sum_f / n * 1000, min_f * 1000, max_f * 1000, hitches);
        say("  render gem %.2f ms, blit gem %.2f ms, gem %lu pixels/frame bijgewerkt\n",
            sum_r / n * 1000, sum_b / n * 1000, (unsigned long)(pix / n));
        say("  per frame: belichting %.2f, herstel %.2f, schaduw %.2f, spiegeling %.2f, bal %.2f ms\n",
            A.t_shade / frames * 1000, A.t_restore / frames * 1000, A.t_shadow / frames * 1000,
            A.t_refl / frames * 1000, A.t_ball / frames * 1000);
        say("  botsingen %d, geluid %u keer afgespeeld, audiofouten %u, belichting %d keer herberekend\n",
            A.bounces, snd_plays, snd_errors, A.ball.swaps);
    }
    rc = RETURN_OK;
out:
    snd_exit();
    anim_free(&A);
    disp_close(&D);
    if (treq) { if (TimerBase) CloseDevice((struct IORequest *)treq); DeleteIORequest((struct IORequest *)treq); }
    if (tport) DeleteMsgPort(tport);
    if (logfh) Close(logfh);
    if (rda) FreeArgs(rda);
    if (IconBase) CloseLibrary(IconBase);
    (void)t_ball;
    return rc;
}
