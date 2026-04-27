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
 * handshake_torture.c — Handshake state machine attack module
 *
 * Probes the 3-message handshake for state machine violations,
 * half-open resource exhaustion, truncation, and bit-flip rejection.
 */

#include "../common.h"
#include <trellis/trellis.h>
#include <trellis/crypto.h>
#include <sodium.h>

#define MODULE_NAME "handshake"

static void test_half_open_flood(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    bb_result_t r;
    BB_RESULT_INIT(r, "half_open_flood", MODULE_NAME);
    r.rss_before = bb_get_rss();
    r.fd_before = bb_get_fd_count();
    double t0 = bb_now_ms();

    uint32_t count = cfg->iterations > 0 ? cfg->iterations : 1000;

    trellis_identity_t alice, bob;
    if (trellis_identity_generate(&alice) != TRELLIS_OK ||
        trellis_identity_generate(&bob) != TRELLIS_OK) {
        r.verdict = BB_SKIP;
        goto done;
    }

    // Feed them Msg1, never send Msg3.
    trellis_handshake_t **responders = calloc(count, sizeof(trellis_handshake_t *));
    if (!responders) {
        r.verdict = BB_OOM;
        goto done;
    }

    trellis_buf_t msg1 = {0};
    {
        trellis_handshake_t *init = trellis_handshake_new(&alice, TRELLIS_ROLE_INITIATOR);
        trellis_handshake_create_msg1(init, &msg1);
        trellis_handshake_free(init);
    }

    uint32_t opened = 0;
    for (uint32_t i = 0; i < count; i++) {
        responders[i] = trellis_handshake_new(&bob, TRELLIS_ROLE_RESPONDER);
        if (!responders[i]) break;

        trellis_buf_t msg2 = {0};
        trellis_err_t err = trellis_handshake_process_msg1(
            responders[i], msg1.data, msg1.len, &msg2);
        trellis_buf_free(&msg2);
        if (err != TRELLIS_OK) break;
        opened++;
    }

    size_t rss_mid = bb_get_rss();

    // Clean up all half-open handshakes.
    for (uint32_t i = 0; i < count; i++)
        trellis_handshake_free(responders[i]);
    free(responders);
    trellis_buf_free(&msg1);

    r.verdict = BB_PASS;
    size_t growth = (rss_mid > r.rss_before) ? rss_mid - r.rss_before : 0;
    BB_DETAIL(r, "opened %u half-open HS, RSS grew %zuKB", opened, growth / 1024);

    // Flag if RSS grew more than 100MB for 1000 half-open handshakes.
    if (growth > 100 * 1024 * 1024 && count <= 1000) {
        r.verdict = BB_FAIL;
        BB_DETAIL(r, "excessive memory: %zuMB for %u half-open HS",
                  growth / (1024*1024), opened);
    }

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    r.fd_after = bb_get_fd_count();
    trellis_identity_destroy(&alice);
    trellis_identity_destroy(&bob);
    cb(&r, ctx);
}

static void test_out_of_order(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    (void)cfg;
    bb_result_t r;
    BB_RESULT_INIT(r, "out_of_order_msg", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    trellis_identity_t alice, bob;
    if (trellis_identity_generate(&alice) != TRELLIS_OK ||
        trellis_identity_generate(&bob) != TRELLIS_OK) { r.verdict = BB_SKIP; goto done; }

    // Generate a valid Msg1.
    trellis_handshake_t *init = trellis_handshake_new(&alice, TRELLIS_ROLE_INITIATOR);
    trellis_buf_t msg1 = {0};
    trellis_handshake_create_msg1(init, &msg1);

    // Try feeding Msg1 to an initiator (wrong role for process_msg1)
    trellis_handshake_t *init2 = trellis_handshake_new(&alice, TRELLIS_ROLE_INITIATOR);
    trellis_buf_t out = {0};
    trellis_err_t err = trellis_handshake_process_msg1(init2, msg1.data, msg1.len, &out);
    trellis_buf_free(&out);

    bool oor_rejected = (err != TRELLIS_OK);

    // Try feeding Msg1 as Msg2 to an initiator that already sent Msg1.
    err = trellis_handshake_process_msg2(init, msg1.data, msg1.len, &out);
    trellis_buf_free(&out);
    bool m1_as_m2_rejected = (err != TRELLIS_OK);

    // Try process_msg3 on a responder in INIT state.
    trellis_handshake_t *resp = trellis_handshake_new(&bob, TRELLIS_ROLE_RESPONDER);
    err = trellis_handshake_process_msg3(resp, msg1.data, msg1.len);
    bool m3_early_rejected = (err != TRELLIS_OK);

    trellis_handshake_free(init);
    trellis_handshake_free(init2);
    trellis_handshake_free(resp);
    trellis_buf_free(&msg1);

    if (oor_rejected && m1_as_m2_rejected && m3_early_rejected) {
        r.verdict = BB_PASS;
    } else {
        r.verdict = BB_FAIL;
        BB_DETAIL(r, "oor=%d m1_as_m2=%d m3_early=%d",
                  oor_rejected, m1_as_m2_rejected, m3_early_rejected);
    }

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    trellis_identity_destroy(&alice);
    trellis_identity_destroy(&bob);
    cb(&r, ctx);
}

static void test_truncated_msg(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    (void)cfg;
    bb_result_t r;
    BB_RESULT_INIT(r, "truncated_msg", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    trellis_identity_t alice, bob;
    if (trellis_identity_generate(&alice) != TRELLIS_OK ||
        trellis_identity_generate(&bob) != TRELLIS_OK) { r.verdict = BB_SKIP; goto done; }

    trellis_handshake_t *init = trellis_handshake_new(&alice, TRELLIS_ROLE_INITIATOR);
    trellis_buf_t msg1 = {0};
    trellis_handshake_create_msg1(init, &msg1);
    trellis_handshake_free(init);

    int truncated_rejected = 0;
    int truncated_tested = 0;

    // Test truncations at various lengths.
    size_t test_lengths[] = { 0, 1, 4, 16, 32, 64, 128 };
    for (size_t i = 0; i < sizeof(test_lengths)/sizeof(test_lengths[0]); i++) {
        if (test_lengths[i] >= msg1.len)
            continue;

        trellis_handshake_t *resp = trellis_handshake_new(&bob, TRELLIS_ROLE_RESPONDER);
        trellis_buf_t out = {0};
        trellis_err_t err = trellis_handshake_process_msg1(
            resp, msg1.data, test_lengths[i], &out);
        trellis_buf_free(&out);
        trellis_handshake_free(resp);

        truncated_tested++;
        if (err != TRELLIS_OK)
            truncated_rejected++;
    }

    trellis_buf_free(&msg1);

    if (truncated_rejected == truncated_tested) {
        r.verdict = BB_PASS;
        BB_DETAIL(r, "%d/%d truncations rejected", truncated_rejected, truncated_tested);
    } else {
        r.verdict = BB_FAIL;
        BB_DETAIL(r, "only %d/%d truncations rejected",
                  truncated_rejected, truncated_tested);
    }

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    trellis_identity_destroy(&alice);
    trellis_identity_destroy(&bob);
    cb(&r, ctx);
}

static void test_bitflip(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    (void)cfg;
    bb_result_t r;
    BB_RESULT_INIT(r, "bitflip_injection", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    trellis_identity_t alice, bob;
    if (trellis_identity_generate(&alice) != TRELLIS_OK ||
        trellis_identity_generate(&bob) != TRELLIS_OK) { r.verdict = BB_SKIP; goto done; }

    trellis_handshake_t *init = trellis_handshake_new(&alice, TRELLIS_ROLE_INITIATOR);
    trellis_buf_t msg1 = {0};
    trellis_handshake_create_msg1(init, &msg1);
    trellis_handshake_free(init);

    int flipped_rejected = 0;
    int flipped_total = 0;

    // Flip one bit at various positions in the message.
    size_t step = msg1.len > 64 ? msg1.len / 32 : 1;
    for (size_t pos = 0; pos < msg1.len; pos += step) {
        for (int bit = 0; bit < 8; bit += 4) {
            uint8_t *copy = malloc(msg1.len);
            if (!copy) break;
            memcpy(copy, msg1.data, msg1.len);
            copy[pos] ^= (1 << bit);

            trellis_handshake_t *resp = trellis_handshake_new(&bob, TRELLIS_ROLE_RESPONDER);
            trellis_buf_t out = {0};
            trellis_err_t err = trellis_handshake_process_msg1(
                resp, copy, msg1.len, &out);
            trellis_buf_free(&out);
            trellis_handshake_free(resp);
            free(copy);

            flipped_total++;
            if (err != TRELLIS_OK)
                flipped_rejected++;
        }
    }

    trellis_buf_free(&msg1);

    double reject_rate = flipped_total > 0
        ? (double)flipped_rejected / (double)flipped_total * 100.0 : 0.0;

    BB_DETAIL(r, "%d/%d bit-flips rejected (%.1f%%)",
              flipped_rejected, flipped_total, reject_rate);

    // At minimum, flipping identity/KEM key bytes should be rejected.
    r.verdict = (reject_rate >= 50.0) ? BB_PASS : BB_FAIL;

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    trellis_identity_destroy(&alice);
    trellis_identity_destroy(&bob);
    cb(&r, ctx);
}

static void test_null_empty(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    (void)cfg;
    bb_result_t r;
    BB_RESULT_INIT(r, "null_empty_inputs", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    trellis_identity_t bob;
    if (trellis_identity_generate(&bob) != TRELLIS_OK) { r.verdict = BB_SKIP; goto done; }

    trellis_handshake_t *resp = trellis_handshake_new(&bob, TRELLIS_ROLE_RESPONDER);
    trellis_buf_t out = {0};
    bool all_rejected = true;

    // NULL data
    trellis_err_t err = trellis_handshake_process_msg1(resp, NULL, 0, &out);
    if (err == TRELLIS_OK) all_rejected = false;
    trellis_buf_free(&out);

    // Empty data.
    uint8_t empty = 0;
    err = trellis_handshake_process_msg1(resp, &empty, 0, &out);
    if (err == TRELLIS_OK) all_rejected = false;
    trellis_buf_free(&out);

    trellis_handshake_free(resp);

    // NULL handshake
    err = trellis_handshake_process_msg1(NULL, &empty, 1, &out);
    if (err == TRELLIS_OK) all_rejected = false;
    trellis_buf_free(&out);

    r.verdict = all_rejected ? BB_PASS : BB_FAIL;

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    trellis_identity_destroy(&bob);
    cb(&r, ctx);
}

int bb_handshake_torture_run(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    test_half_open_flood(cfg, cb, ctx);
    test_out_of_order(cfg, cb, ctx);
    test_truncated_msg(cfg, cb, ctx);
    test_bitflip(cfg, cb, ctx);
    test_null_empty(cfg, cb, ctx);
    return 0;
}
