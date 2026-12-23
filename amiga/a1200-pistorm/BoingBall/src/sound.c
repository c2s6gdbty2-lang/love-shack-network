/* sound.c - "boing" bij iedere botsing via audio.device (Paula), stereo gepand naar de balpositie.
 * Het geluid wordt bij het starten gesynthetiseerd (geen sample uit 1984 meegeleverd):
 * een diepe, resonerende dreun met dalende toonhoogte, boventonen en een korte aanslag. */
#include <exec/memory.h>
#include <exec/execbase.h>
#include <devices/audio.h>
#include <exec/errors.h>
#include <proto/exec.h>
#include <clib/alib_protos.h>
#include <math.h>
#include "boing.h"

extern struct ExecBase *SysBase;

#define RATE 16000
#define LEN  (RATE * 42 / 100)       /* 0,42 s */

static struct MsgPort *port;
static struct IOAudio *io[2];        /* 0 = links, 1 = rechts */
static int busy[2], opened;
static ULONG allmask;
static BYTE *sample;
static UWORD period;
unsigned int snd_plays, snd_errors;
int snd_is_open(void) { return opened; }

void boing_synth(signed char *s, int len, int rate);   /* snd_synth.c */

int snd_init(void)
{
    static UBYTE chans[] = { 3, 5, 10, 12 };   /* één linker (0/3) + één rechter (1/2) kanaal */
    ULONG clock = SysBase->ex_EClockFrequency * 5;   /* PAL 3546895, NTSC 3579545 */
    sample = AllocVec(LEN + 2, MEMF_CHIP | MEMF_CLEAR);
    port = CreateMsgPort();
    io[0] = port ? (struct IOAudio *)CreateIORequest(port, sizeof(struct IOAudio)) : 0;
    io[1] = port ? (struct IOAudio *)CreateIORequest(port, sizeof(struct IOAudio)) : 0;
    if (!sample || !io[0] || !io[1]) { snd_exit(); return 0; }
    boing_synth((signed char *)sample, LEN, RATE);
    period = (UWORD)(clock / RATE);
    io[0]->ioa_Request.io_Message.mn_Node.ln_Pri = 50;
    io[0]->ioa_Data = chans;
    io[0]->ioa_Length = sizeof(chans);
    io[0]->ioa_AllocKey = 0;
    if (OpenDevice((CONST_STRPTR)AUDIONAME, 0, (struct IORequest *)io[0], 0)) { snd_exit(); return 0; }
    opened = 1;
    allmask = (ULONG)io[0]->ioa_Request.io_Unit;
    {
        struct MsgPort *keep = io[1]->ioa_Request.io_Message.mn_ReplyPort;
        CopyMem(io[0], io[1], sizeof(struct IOAudio));
        io[1]->ioa_Request.io_Message.mn_ReplyPort = keep;
    }
    io[0]->ioa_Request.io_Unit = (struct Unit *)(allmask & 9);   /* links: kanaal 0 of 3 */
    io[1]->ioa_Request.io_Unit = (struct Unit *)(allmask & 6);   /* rechts: kanaal 1 of 2 */
    return 1;
}

void snd_play(float pan, int vol)
{
    int c, v[2];
    if (!opened) return;
    if (pan < 0) pan = 0; if (pan > 1) pan = 1;
    v[0] = (int)(vol * (1.0f - 0.75f * pan));
    v[1] = (int)(vol * (0.25f + 0.75f * pan));
    for (c = 0; c < 2; c++) {
        struct IOAudio *a = io[c];
        if (busy[c]) {
            if (!CheckIO((struct IORequest *)a)) AbortIO((struct IORequest *)a);
            WaitIO((struct IORequest *)a);
            if (a->ioa_Request.io_Error && a->ioa_Request.io_Error != IOERR_ABORTED) snd_errors++;
            busy[c] = 0;
        }
        a->ioa_Request.io_Command = CMD_WRITE;
        a->ioa_Request.io_Flags = ADIOF_PERVOL;
        a->ioa_Data = (UBYTE *)sample;
        a->ioa_Length = LEN & ~1;
        a->ioa_Period = period;
        a->ioa_Volume = v[c] > 64 ? 64 : v[c];
        a->ioa_Cycles = 1;
        BeginIO((struct IORequest *)a);
        busy[c] = 1;
    }
    snd_plays++;
}

void snd_exit(void)
{
    int c;
    if (opened) {
        for (c = 0; c < 2; c++)
            if (busy[c]) {
                if (!CheckIO((struct IORequest *)io[c])) AbortIO((struct IORequest *)io[c]);
                WaitIO((struct IORequest *)io[c]);
                busy[c] = 0;
                /* fout bij het afspelen tellen (anders dan afgebroken) */
                if (io[c]->ioa_Request.io_Error && io[c]->ioa_Request.io_Error != IOERR_ABORTED) snd_errors++;
            }
        io[0]->ioa_Request.io_Unit = (struct Unit *)allmask;   /* alle kanalen vrijgeven */
        CloseDevice((struct IORequest *)io[0]);
        opened = 0;
    }
    if (io[0]) DeleteIORequest((struct IORequest *)io[0]);
    if (io[1]) DeleteIORequest((struct IORequest *)io[1]);
    if (port) DeleteMsgPort(port);
    if (sample) FreeVec(sample);
    io[0] = io[1] = 0; port = 0; sample = 0;
}
