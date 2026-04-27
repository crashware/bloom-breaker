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
 * greenhouse_probe.c — Greenhouse anonymity probing module
 *
 * Probes greenhouse service descriptor handling for resource exhaustion,
 * malformed input rejection, and metadata leakage.
 */

#include "../common.h"
#include <trellis/trellis.h>
#include <trellis/greenhouse.h>
#include <trellis/crypto.h>
#include <sodium.h>
#include <uv.h>

#define MODULE_NAME "greenhouse"

static void test_malformed_descriptor(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    (void)cfg;
    bb_result_t r;
    BB_RESULT_INIT(r, "malformed_descriptor", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    int rejected = 0;
    int tested = 0;

    // Feed garbage to greenhouse descriptor parsing because garbage is good
    for (int trial = 0; trial < 100; trial++) {
        size_t len = (size_t)(randombytes_uniform(512) + 1);
        uint8_t *garbage = malloc(len);
        if (!garbage) continue;
        randombytes_buf(garbage, len);

        trellis_service_descriptor_t desc;
        memset(&desc, 0, sizeof(desc));
        trellis_err_t err = trellis_descriptor_deserialize(garbage, len, &desc);

        tested++;
        if (err != TRELLIS_OK) {
            rejected++;
        } else {
            trellis_descriptor_free(&desc);
        }

        free(garbage);
    }

    BB_DETAIL(r, "rejected %d/%d garbage descriptors", rejected, tested);
    r.verdict = (rejected == tested) ? BB_PASS : BB_FAIL;

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    cb(&r, ctx);
}

static void test_bloom_address_parsing(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    (void)cfg;
    bb_result_t r;
    BB_RESULT_INIT(r, "bloom_addr_parsing", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    trellis_identity_t id;
    if (trellis_identity_generate(&id) != TRELLIS_OK) { r.verdict = BB_SKIP; goto done; }

    trellis_identity_public_t pub;
    trellis_identity_public_from(&id, &pub);

    trellis_bloom_addr_t addr;
    trellis_err_t err = trellis_bloom_addr_from_fingerprint(&pub.fingerprint, &addr);

    bool valid_roundtrip = false;
    if (err == TRELLIS_OK) {
        trellis_bloom_addr_t parsed;
        err = trellis_bloom_addr_parse(addr.uri, &parsed);
        valid_roundtrip = (err == TRELLIS_OK &&
                          trellis_fingerprint_eq(&parsed.fingerprint, &pub.fingerprint));
    }

    const char *bad_uris[] = {
        "",
        "bloom:",
        "bloom:notbase32",
        "bloom:AAAA@",
        "notbloom:something",
        NULL,
    };

    int bad_rejected = 0;
    int bad_tested = 0;
    for (int i = 0; bad_uris[i]; i++) {
        trellis_bloom_addr_t parsed;
        bad_tested++;
        if (trellis_bloom_addr_parse(bad_uris[i], &parsed) != TRELLIS_OK)
            bad_rejected++;
    }

    BB_DETAIL(r, "roundtrip=%s bad_rejected=%d/%d",
              valid_roundtrip ? "ok" : "FAIL", bad_rejected, bad_tested);

    r.verdict = (valid_roundtrip && bad_rejected == bad_tested) ? BB_PASS : BB_FAIL;

    trellis_identity_destroy(&id);

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    cb(&r, ctx);
}

static void test_surb_garbage(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    (void)cfg;
    bb_result_t r;
    BB_RESULT_INIT(r, "surb_garbage", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    int rejected = 0;
    for (int i = 0; i < 50; i++) {
        size_t len = (size_t)(randombytes_uniform(256) + 1);
        uint8_t *garbage = malloc(len);
        if (!garbage) continue;
        randombytes_buf(garbage, len);

        trellis_surb_t *surb = NULL;
        trellis_err_t err = trellis_surb_deserialize(garbage, len, &surb);
        if (err != TRELLIS_OK)
            rejected++;
        if (surb)
            trellis_surb_free(surb);
        free(garbage);
    }

    BB_DETAIL(r, "rejected %d/50 garbage SURBs", rejected);
    r.verdict = (rejected == 50) ? BB_PASS : BB_FAIL;

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    cb(&r, ctx);
}

int bb_greenhouse_probe_run(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    test_malformed_descriptor(cfg, cb, ctx);
    test_bloom_address_parsing(cfg, cb, ctx);
    test_surb_garbage(cfg, cb, ctx);
    return 0;
}
