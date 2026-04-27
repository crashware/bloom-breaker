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

/*
 * bloom-breaker — adversarial testing tool for libtrellis
 *
 * White-box attack modules that link directly against libtrellis and
 * exercise internal APIs with malicious inputs to find crash bugs,
 * resource exhaustion paths, state corruption, and protocol violations.
 */

#include "common.h"

#include <trellis/trellis.h>
#include <getopt.h>

extern void bb_report_json(const bb_result_t *r, void *ctx);
extern void bb_report_tap(const bb_result_t *r, void *ctx);
extern void bb_report_tap_reset(void);
extern void bb_report_plain(const bb_result_t *r, void *ctx);
extern void bb_report_accumulate(const bb_result_t *r, void *ctx);
extern void bb_report_print_summary(void);
extern void bb_report_reset_summary(void);
extern int  bb_report_exit_code(void);

static const bb_module_t g_modules[] = {
    { "handshake",  bb_handshake_torture_run },
    { "ratchet",    bb_ratchet_desync_run },
    { "dht",        bb_dht_adversary_run },
    { "gossip",     bb_gossip_amplification_run },
    { "morph",      bb_morph_fingerprint_run },
    { "treekem",    bb_treekem_attacks_run },
    { "greenhouse", bb_greenhouse_probe_run },
};

#define NUM_MODULES (sizeof(g_modules) / sizeof(g_modules[0]))

typedef struct report_ctx {
    bb_result_cb primary;
    void        *primary_ctx;
} report_ctx_t;

static void combined_report(const bb_result_t *r, void *ctx)
{
    report_ctx_t *rc = (report_ctx_t *)ctx;
    rc->primary(r, rc->primary_ctx);
    bb_report_accumulate(r, NULL);
}

static void print_usage(const char *prog)
{
    fprintf(stderr,
        "Usage: %s [OPTIONS]\n\n"
        "Options:\n"
        "  --module=NAME    Run specific module (default: all)\n"
        "  --iterations=N   Override iteration count (default: per-module)\n"
        "  --report=FORMAT  Output format: plain, json, tap (default: plain)\n"
        "  --verbose        Enable verbose output\n"
        "  --list           List available modules\n"
        "  --help           Show this help\n\n"
        "Modules:\n", prog);
    for (size_t i = 0; i < NUM_MODULES; i++)
        fprintf(stderr, "  %s\n", g_modules[i].name);
}

int main(int argc, char **argv)
{
    bb_config_t cfg = {
        .iterations  = 0,
        .verbose     = false,
        .json_output = false,
    };

    const char *module_filter = NULL;
    bb_result_cb report_fn = bb_report_plain;
    void *report_ctx = NULL;

    static struct option long_opts[] = {
        { "module",     required_argument, NULL, 'm' },
        { "iterations", required_argument, NULL, 'n' },
        { "report",     required_argument, NULL, 'r' },
        { "verbose",    no_argument,       NULL, 'v' },
        { "list",       no_argument,       NULL, 'l' },
        { "help",       no_argument,       NULL, 'h' },
        { NULL, 0, NULL, 0 },
    };

    int opt;
    while ((opt = getopt_long(argc, argv, "m:n:r:vlh", long_opts, NULL)) != -1) {
        switch (opt) {
        case 'm': module_filter = optarg; break;
        case 'n': cfg.iterations = (uint32_t)atoi(optarg); break;
        case 'r':
            if (strcmp(optarg, "json") == 0) {
                report_fn = bb_report_json;
                cfg.json_output = true;
            } else if (strcmp(optarg, "tap") == 0) {
                report_fn = bb_report_tap;
                bb_report_tap_reset();
            } else {
                report_fn = bb_report_plain;
            }
            break;
        case 'v': cfg.verbose = true; break;
        case 'l':
            for (size_t i = 0; i < NUM_MODULES; i++)
                printf("%s\n", g_modules[i].name);
            return 0;
        case 'h':
        default:
            print_usage(argv[0]);
            return (opt == 'h') ? 0 : 1;
        }
    }

    trellis_err_t err = trellis_crypto_init();
    if (err != TRELLIS_OK) {
        fprintf(stderr, "trellis_crypto_init failed: %s\n", trellis_err_str(err));
        return 1;
    }

    if (!cfg.json_output) {
        printf("bloom-breaker — adversarial tester for libtrellis %s\n\n",
               trellis_version());
    }

    bb_report_reset_summary();

    report_ctx_t rc = { .primary = report_fn, .primary_ctx = report_ctx };

    int modules_run = 0;
    for (size_t i = 0; i < NUM_MODULES; i++) {
        if (module_filter && strcmp(module_filter, g_modules[i].name) != 0)
            continue;

        if (!cfg.json_output)
            printf("[%s]\n", g_modules[i].name);

        g_modules[i].run(&cfg, combined_report, &rc);
        modules_run++;
    }

    if (modules_run == 0 && module_filter) {
        fprintf(stderr, "Unknown module: %s\n", module_filter);
        trellis_crypto_cleanup();
        return 1;
    }

    if (!cfg.json_output)
        bb_report_print_summary();

    trellis_crypto_cleanup();
    return bb_report_exit_code();
}
