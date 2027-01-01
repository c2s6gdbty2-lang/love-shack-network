/* SPDX-FileCopyrightText: 2026-2027 The Love Shack Network contributors
 * SPDX-License-Identifier: MIT
 *
 * PortCheck HOST/A,PORT/A/N,TIMEOUT/N - can this TCP port be reached?
 * Return code: 0 reachable, 5 not reachable, 10 no network, 20 wrong arguments.
 * Connects once and closes again. Sends nothing, writes nothing.
 */
#include <exec/types.h>
#include <dos/dos.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <netdb.h>
#include <errno.h>
#include <string.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <proto/bsdsocket.h>

static const char __attribute__((used)) version[] = "$VER: PortCheck 1.0 (1.1.2027) Love Shack Network";
struct Library *SocketBase;

static LONG probe(const char *host, LONG port, LONG seconds)
{
    struct sockaddr_in a;
    struct hostent *h;
    struct timeval t;
    fd_set w;
    LONG s, one = 1, err = 0, rc = 5;
    socklen_t len = sizeof err;
    ULONG ip = inet_addr((STRPTR)host);

    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_port = (UWORD)port;
    if (ip == 0xffffffffUL) {
        h = gethostbyname((STRPTR)host);
        if (!h || !h->h_addr)
            return 5;
        memcpy(&ip, h->h_addr, 4);
    }
    a.sin_addr.s_addr = ip;
    s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0)
        return 5;
    IoctlSocket(s, FIONBIO, (APTR)&one);
    if (connect(s, (struct sockaddr *)&a, sizeof a) == 0) {
        rc = 0;
    } else {
        err = Errno();
        if (err == EINPROGRESS || err == EWOULDBLOCK) {
            FD_ZERO(&w);
            FD_SET(s, &w);
            t.tv_sec = seconds;
            t.tv_usec = 0;
            err = 0;
            if (WaitSelect(s + 1, 0, &w, 0, &t, 0) > 0 &&
                getsockopt(s, SOL_SOCKET, SO_ERROR, &err, &len) == 0 && err == 0)
                rc = 0;
        }
    }
    CloseSocket(s);
    return rc;
}

int main(void)
{
    LONG arg[3] = {0}, seconds, rc;
    struct RDArgs *rd = ReadArgs((STRPTR)"HOST/A,PORT/A/N,TIMEOUT/N", arg, 0);

    if (!rd) {
        PrintFault(IoErr(), (STRPTR)"PortCheck");
        return 20;
    }
    seconds = arg[2] ? *(LONG *)arg[2] : 4;
    if (seconds < 1 || seconds > 30)
        seconds = 4;
    SocketBase = OpenLibrary((STRPTR)"bsdsocket.library", 3);
    rc = SocketBase ? probe((const char *)arg[0], *(LONG *)arg[1], seconds) : 10;
    if (SocketBase)
        CloseLibrary(SocketBase);
    PutStr(rc == 0 ? (STRPTR)"reachable\n" : rc == 5 ? (STRPTR)"not reachable\n" : (STRPTR)"no network\n");
    FreeArgs(rd);
    return rc;
}
