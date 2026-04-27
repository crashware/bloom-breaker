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

#ifndef BLOOM_BREAKER_COMMON_H
#define BLOOM_BREAKER_COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <time.h>
#include <signal.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum bb_verdict {
    BB_PASS    = 0,
    BB_FAIL    = 1,
    BB_CRASH   = 2,
    BB_TIMEOUT = 3,
    BB_OOM     = 4,
    BB_SKIP    = 5,
} bb_verdict_t;

static inline const char *bb_verdict_str(bb_verdict_t v)
{
    switch (v) {
    case BB_PASS:    return "PASS";
    case BB_FAIL:    return "FAIL";
    case BB_CRASH:   return "CRASH";
    case BB_TIMEOUT: return "TIMEOUT";
    case BB_OOM:     return "OOM";
    case BB_SKIP:    return "SKIP";
    }
    return "UNKNOWN";
}

typedef struct bb_result {
    const char  *name;
    const char  *module;
    bb_verdict_t verdict;
    double       elapsed_ms;
    size_t       rss_before;
    size_t       rss_after;
    size_t       fd_before;
    size_t       fd_after;
    char         detail[512];
} bb_result_t;

typedef struct bb_config {
    uint32_t iterations;
    bool     verbose;
    bool     json_output;
} bb_config_t;

typedef void (*bb_result_cb)(const bb_result_t *result, void *ctx);

typedef struct bb_module {
    const char *name;
    int       (*run)(const bb_config_t *cfg, bb_result_cb cb, void *ctx);
} bb_module_t;

static inline double bb_now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

#define BB_RESULT_INIT(r, n, m) do {       \
    memset(&(r), 0, sizeof(r));            \
    (r).name   = (n);                      \
    (r).module = (m);                      \
} while (0)

#define BB_DETAIL(r, fmt, ...) \
    snprintf((r).detail, sizeof((r).detail), fmt, ##__VA_ARGS__)

int bb_handshake_torture_run(const bb_config_t *cfg, bb_result_cb cb, void *ctx);
int bb_ratchet_desync_run(const bb_config_t *cfg, bb_result_cb cb, void *ctx);
int bb_dht_adversary_run(const bb_config_t *cfg, bb_result_cb cb, void *ctx);
int bb_gossip_amplification_run(const bb_config_t *cfg, bb_result_cb cb, void *ctx);
int bb_morph_fingerprint_run(const bb_config_t *cfg, bb_result_cb cb, void *ctx);
int bb_treekem_attacks_run(const bb_config_t *cfg, bb_result_cb cb, void *ctx);
int bb_greenhouse_probe_run(const bb_config_t *cfg, bb_result_cb cb, void *ctx);

size_t bb_get_rss(void);
size_t bb_get_fd_count(void);

#ifdef __cplusplus
}
#endif

#endif /* BLOOM_BREAKER_COMMON_H */
