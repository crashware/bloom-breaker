/*
===============================================================================
                                Author: cRash
                            Date: April 25th, 2026
                Comments: Special thanks to Kate and everyone 
                who's ever believed in me -- you're the best!
===============================================================================
                                                               :
                                                              ::
                                                             ::
                                                             ::
                                                            ::
                                                            ::
                                              __           ::
                   _..-'/-¯¯--/_          ,.--. ''.     |`\=,..
                -:--.---''-..  /_         |\\_\..  \    `-.=._/
                .-|¯         '.  \         \_ \-`/\ |    ::`
                  /  @  \      \  -_   _..--|-\¯¯``'--.-/_\
                  |   .-'|      \  \\-'\_/     ¯/-.|-.\_\_/
                  \_./` /        \_//-''/    .-'
                       |           '-/'@====/              _.--.
                   __.'             /¯¯'-. \-'.          _/   /¯'
                .''____|   /       |'--\__\/-._        .'    |
                 \ \_. \  |       _| -/        \-.__  /     /
                  \___\ '/   _.  ('-..| /       '_  ''   _.'
                        /  .'     ¯¯¯¯ /        | ``'--''
                       (  / ¯```¯¯¯¯¯|-|        |
                        \ \_.         \ \      /
                         \___\         '.'.   /
                                         /    |
                                        /   .'
                                       /  .' |
                                     .'  / \  \
                                    /___| /___'
===============================================================================
"
                               ==Phrack Inc.==

                    Volume One, Issue 7, Phile 3 of 10

=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=
The following was written shortly after my arrest...

                       \/\The Conscience of a Hacker/\/

                                      by

                               +++The Mentor+++

                          Written on January 8, 1986
=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=

        Another one got caught today, it's all over the papers.  "Teenager
Arrested in Computer Crime Scandal", "Hacker Arrested after Bank Tampering"...
        Damn kids.  They're all alike.

        But did you, in your three-piece psychology and 1950's technobrain,
ever take a look behind the eyes of the hacker?  Did you ever wonder what
made him tick, what forces shaped him, what may have molded him?
        I am a hacker, enter my world...
        Mine is a world that begins with school... I'm smarter than most of
the other kids, this crap they teach us bores me...
        Damn underachiever.  They're all alike.

        I'm in junior high or high school.  I've listened to teachers explain
for the fifteenth time how to reduce a fraction.  I understand it.  "No, Ms.
Smith, I didn't show my work.  I did it in my head..."
        Damn kid.  Probably copied it.  They're all alike.

        I made a discovery today.  I found a computer.  Wait a second, this is
cool.  It does what I want it to.  If it makes a mistake, it's because I
screwed it up.  Not because it doesn't like me...
                Or feels threatened by me...
                Or thinks I'm a smart ass...
                Or doesn't like teaching and shouldn't be here...
        Damn kid.  All he does is play games.  They're all alike.

        And then it happened... a door opened to a world... rushing through
the phone line like heroin through an addict's veins, an electronic pulse is
sent out, a refuge from the day-to-day incompetencies is sought... a board is
found.
        "This is it... this is where I belong..."
        I know everyone here... even if I've never met them, never talked to
them, may never hear from them again... I know you all...
        Damn kid.  Tying up the phone line again.  They're all alike...

        You bet your ass we're all alike... we've been spoon-fed baby food at
school when we hungered for steak... the bits of meat that you did let slip
through were pre-chewed and tasteless.  We've been dominated by sadists, or
ignored by the apathetic.  The few that had something to teach found us will-
ing pupils, but those few are like drops of water in the desert.

        This is our world now... the world of the electron and the switch, the
beauty of the baud.  We make use of a service already existing without paying
for what could be dirt-cheap if it wasn't run by profiteering gluttons, and
you call us criminals.  We explore... and you call us criminals.  We seek
after knowledge... and you call us criminals.  We exist without skin color,
without nationality, without religious bias... and you call us criminals.
You build atomic bombs, you wage wars, you murder, cheat, and lie to us
and try to make us believe it's for our own good, yet we're the criminals.

        Yes, I am a criminal.  My crime is that of curiosity.  My crime is
that of judging people by what they say and think, not what they look like.
My crime is that of outsmarting you, something that you will never forgive me
for.

        I am a hacker, and this is my manifesto.  You may stop this individual,
but you can't stop us all... after all, we're all alike.

                               +++The Mentor+++
"
===============================================================================
                                 .,ad88888ba,.    
                             .,ad8888888888888a,  
                            d8P"""98888P"""98888b,
                            9b    d8888,    `9888B
                          ,d88aaa8888888b,,,d888P'
                         d8888888888888888888888b 
                        d888888P""98888888888888P 
                        88888P'    9888888888888  
                        `98P'       9888888888P'  
                                     `"9888P"'    
                                        `"'
===============================================================================
*/

#include "../common.h"

#include <stdio.h>
#include <string.h>

void bb_report_json(const bb_result_t *r, void *ctx)
{
    FILE *out = ctx ? (FILE *)ctx : stdout;
    fprintf(out,
        "{\"module\":\"%s\",\"test\":\"%s\",\"verdict\":\"%s\","
        "\"elapsed_ms\":%.2f,\"rss_before\":%zu,\"rss_after\":%zu,"
        "\"fd_before\":%zu,\"fd_after\":%zu",
        r->module, r->name, bb_verdict_str(r->verdict),
        r->elapsed_ms, r->rss_before, r->rss_after,
        r->fd_before, r->fd_after);

    if (r->detail[0])
        fprintf(out, ",\"detail\":\"%s\"", r->detail);
    fprintf(out, "}\n");
    fflush(out);
}

static int g_tap_counter = 0;

void bb_report_tap(const bb_result_t *r, void *ctx)
{
    (void)ctx;
    g_tap_counter++;
    const char *ok = (r->verdict == BB_PASS) ? "ok" : "not ok";
    printf("%s %d - [%s] %s", ok, g_tap_counter, r->module, r->name);
    if (r->detail[0])
        printf(" # %s", r->detail);
    printf("\n");
    fflush(stdout);
}

void bb_report_tap_reset(void)
{
    g_tap_counter = 0;
}

void bb_report_plain(const bb_result_t *r, void *ctx)
{
    (void)ctx;
    const char *color = "";
    const char *reset = "\033[0m";
    switch (r->verdict) {
    case BB_PASS:    color = "\033[32m"; break;
    case BB_FAIL:    color = "\033[31m"; break;
    case BB_CRASH:   color = "\033[91m"; break;
    case BB_TIMEOUT: color = "\033[33m"; break;
    case BB_OOM:     color = "\033[35m"; break;
    case BB_SKIP:    color = "\033[90m"; break;
    }
    printf("  %s%-7s%s [%s] %-45s %.1fms",
           color, bb_verdict_str(r->verdict), reset,
           r->module, r->name, r->elapsed_ms);

    if (r->rss_after > r->rss_before + 1024*1024) {
        size_t delta = r->rss_after - r->rss_before;
        printf("  RSS +%zuKB", delta / 1024);
    }
    if (r->detail[0])
        printf("  (%s)", r->detail);
    printf("\n");
    fflush(stdout);
}

typedef struct bb_summary {
    int total;
    int passed;
    int failed;
    int crashed;
    int timeout;
    int oom;
    int skipped;
} bb_summary_t;

static bb_summary_t g_summary;

void bb_report_accumulate(const bb_result_t *r, void *ctx)
{
    (void)ctx;
    g_summary.total++;
    switch (r->verdict) {
    case BB_PASS:    g_summary.passed++;  break;
    case BB_FAIL:    g_summary.failed++;  break;
    case BB_CRASH:   g_summary.crashed++; break;
    case BB_TIMEOUT: g_summary.timeout++; break;
    case BB_OOM:     g_summary.oom++;     break;
    case BB_SKIP:    g_summary.skipped++; break;
    }
}

void bb_report_print_summary(void)
{
    printf("\n--- bloom-breaker summary ---\n");
    printf("Total: %d  Pass: %d  Fail: %d  Crash: %d  Timeout: %d  OOM: %d  Skip: %d\n",
           g_summary.total, g_summary.passed, g_summary.failed,
           g_summary.crashed, g_summary.timeout, g_summary.oom,
           g_summary.skipped);
}

void bb_report_reset_summary(void)
{
    memset(&g_summary, 0, sizeof(g_summary));
}

int bb_report_exit_code(void)
{
    return (g_summary.failed + g_summary.crashed + g_summary.oom > 0) ? 1 : 0;
}
