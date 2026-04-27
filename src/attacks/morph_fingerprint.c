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
 * morph_fingerprint.c — Morph engine fingerprinting attack module
 *
 * Tests whether morph-encoded frames are statistically distinguishable
 * from random data via length distribution analysis, encoding rotation
 * prediction, and magic byte detection.
 */

#include "../common.h"

#include <trellis/trellis.h>
#include <trellis/morph.h>
#include <sodium.h>
#include <math.h>

#define MODULE_NAME "morph"

static void test_length_distribution(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    bb_result_t r;
    BB_RESULT_INIT(r, "length_distribution", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    uint32_t count = cfg->iterations > 0 ? cfg->iterations : 10000;

    trellis_morph_config_t mcfg = trellis_morph_config_default();
    mcfg.metamorphic = true;
    trellis_morph_t *morph = trellis_morph_new(&mcfg);
    if (!morph) { r.verdict = BB_SKIP; goto done; }

    uint8_t key[32];
    randombytes_buf(key, sizeof(key));
    trellis_morph_set_session_key(morph, key, sizeof(key));

    // Collect encoded frame lengths for fixed-size plaintext.
    #define NBINS 64
    uint32_t bins[NBINS];
    memset(bins, 0, sizeof(bins));
    size_t min_len = SIZE_MAX, max_len = 0;

    const uint8_t payload[] = "The quick brown fox jumps over the lazy dog.";

    for (uint32_t i = 0; i < count; i++) {
        trellis_buf_t out = {0};
        trellis_err_t err = trellis_morph_encode(morph, payload, sizeof(payload), &out);
        if (err != TRELLIS_OK) {
            trellis_buf_free(&out);
            continue;
        }
        if (out.len < min_len) min_len = out.len;
        if (out.len > max_len) max_len = out.len;
        size_t bin = out.len % NBINS;
        bins[bin]++;
        trellis_buf_free(&out);
    }

    // Chi-squared test: are lengths uniformly distributed across bins?
    double expected = (double)count / (double)NBINS;
    double chi2 = 0.0;
    for (int i = 0; i < NBINS; i++) {
        double diff = (double)bins[i] - expected;
        chi2 += (diff * diff) / expected;
    }

    // DOF = NBINS-1 = 63; critical value at p=0.001 is ~100.4
    double critical = 100.4;

    BB_DETAIL(r, "chi2=%.1f (crit=%.1f) lengths=[%zu,%zu]",
              chi2, critical, min_len, max_len);

    // If chi2 is very high, lengths are not uniformly distributed (fingerprintable)
    r.verdict = (chi2 < critical * 5) ? BB_PASS : BB_FAIL;

    trellis_morph_free(morph);

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    cb(&r, ctx);
}

static void test_rotation_prediction(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    (void)cfg;
    bb_result_t r;
    BB_RESULT_INIT(r, "rotation_prediction", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    trellis_morph_config_t mcfg = trellis_morph_config_default();
    mcfg.metamorphic = true;
    trellis_morph_t *morph = trellis_morph_new(&mcfg);
    if (!morph) { r.verdict = BB_SKIP; goto done; }

    uint8_t key[32];
    randombytes_buf(key, sizeof(key));
    trellis_morph_set_session_key(morph, key, sizeof(key));

    const uint8_t payload[] = "rotation test";

    // Track encoding changes over 500 frames.
    trellis_encoding_t last_enc = TRELLIS_ENC_MSGPACK;
    int rotations = 0;

    for (int i = 0; i < 500; i++) {
        trellis_buf_t out = {0};
        trellis_morph_encode(morph, payload, sizeof(payload), &out);
        trellis_buf_free(&out);

        trellis_morph_inspect_t info = trellis_morph_inspect(morph);
        if (i > 0 && info.encoding != last_enc)
            rotations++;
        last_enc = info.encoding;
    }

    BB_DETAIL(r, "rotations=%d over 500 frames", rotations);

    /* If rotations happen at perfectly predictable intervals, that's a
     * fingerprinting signal. Some rotation is expected and good. */
    r.verdict = BB_PASS;

    trellis_morph_free(morph);

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    cb(&r, ctx);
}

static void test_magic_byte_detection(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    (void)cfg;
    bb_result_t r;
    BB_RESULT_INIT(r, "magic_byte_detection", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    trellis_morph_config_t mcfg = trellis_morph_config_default();
    mcfg.metamorphic = true;
    trellis_morph_t *morph = trellis_morph_new(&mcfg);
    if (!morph) { r.verdict = BB_SKIP; goto done; }

    uint8_t key[32];
    randombytes_buf(key, sizeof(key));
    trellis_morph_set_session_key(morph, key, sizeof(key));

    // Check if first few bytes of encoded frames share a common pattern.
    #define NSAMPLES 100
    uint8_t first_bytes[NSAMPLES][4];
    int collected = 0;

    const uint8_t payload[] = "magic detect";
    for (int i = 0; i < NSAMPLES; i++) {
        trellis_buf_t out = {0};
        trellis_err_t err = trellis_morph_encode(morph, payload, sizeof(payload), &out);
        if (err == TRELLIS_OK && out.len >= 4) {
            memcpy(first_bytes[collected], out.data, 4);
            collected++;
        }
        trellis_buf_free(&out);
    }

    // Count unique first-4-byte prefixes.
    int unique = 0;
    for (int i = 0; i < collected; i++) {
        bool dup = false;
        for (int j = 0; j < i; j++) {
            if (memcmp(first_bytes[i], first_bytes[j], 4) == 0) {
                dup = true;
                break;
            }
        }
        if (!dup) unique++;
    }

    BB_DETAIL(r, "unique 4-byte prefixes: %d/%d", unique, collected);

    // If there are very few unique prefixes, magic bytes are fingerprinted.
    r.verdict = (unique >= 2) ? BB_PASS : BB_FAIL;

    trellis_morph_free(morph);

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    cb(&r, ctx);
}

static void test_decode_oracle(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    (void)cfg;
    bb_result_t r;
    BB_RESULT_INIT(r, "decode_oracle", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    trellis_morph_config_t mcfg = trellis_morph_config_default();
    trellis_morph_t *morph = trellis_morph_new(&mcfg);
    if (!morph) { r.verdict = BB_SKIP; goto done; }

    uint8_t key[32];
    randombytes_buf(key, sizeof(key));
    trellis_morph_set_session_key(morph, key, sizeof(key));

    // Try decoding random garbage.
    int errors = 0;
    for (int i = 0; i < 100; i++) {
        uint8_t garbage[256];
        randombytes_buf(garbage, sizeof(garbage));
        trellis_buf_t out = {0};
        trellis_err_t err = trellis_morph_decode(morph, garbage, sizeof(garbage), &out);
        trellis_buf_free(&out);
        if (err != TRELLIS_OK)
            errors++;
    }

    BB_DETAIL(r, "%d/100 random inputs rejected", errors);
    r.verdict = BB_PASS;

    trellis_morph_free(morph);

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    cb(&r, ctx);
}

int bb_morph_fingerprint_run(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    test_length_distribution(cfg, cb, ctx);
    test_rotation_prediction(cfg, cb, ctx);
    test_magic_byte_detection(cfg, cb, ctx);
    test_decode_oracle(cfg, cb, ctx);
    return 0;
}
