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
 * ratchet_desync.c — Ratchet desync attack module
 *
 * Targets trellis_ratchet_encrypt / trellis_ratchet_decrypt to probe
 * counter validation, chain key corruption resistance, PQC flag forgery,
 * and overflow handling.
 */

#include "../common.h"

#include <trellis/trellis.h>
#include <trellis/crypto.h>
#include <sodium.h>

#define MODULE_NAME "ratchet"

// Helper: complete a full handshake and produce two ratchets.
static int make_ratchet_pair(trellis_ratchet_t **out_send,
                             trellis_ratchet_t **out_recv)
{
    trellis_identity_t alice, bob;
    if (trellis_identity_generate(&alice) != TRELLIS_OK ||
        trellis_identity_generate(&bob) != TRELLIS_OK)
        goto fail;

    trellis_handshake_t *hs_a = trellis_handshake_new(&alice, TRELLIS_ROLE_INITIATOR);
    trellis_handshake_t *hs_b = trellis_handshake_new(&bob, TRELLIS_ROLE_RESPONDER);
    if (!hs_a || !hs_b) goto fail_hs;

    trellis_buf_t msg1 = {0}, msg2 = {0}, msg3 = {0};

    if (trellis_handshake_create_msg1(hs_a, &msg1) != TRELLIS_OK) goto fail_buf;
    if (trellis_handshake_process_msg1(hs_b, msg1.data, msg1.len, &msg2) != TRELLIS_OK)
        goto fail_buf;
    if (trellis_handshake_process_msg2(hs_a, msg2.data, msg2.len, &msg3) != TRELLIS_OK)
        goto fail_buf;
    if (trellis_handshake_process_msg3(hs_b, msg3.data, msg3.len) != TRELLIS_OK)
        goto fail_buf;

    *out_send = trellis_ratchet_init_from_handshake(hs_a);
    *out_recv = trellis_ratchet_init_from_handshake(hs_b);

    trellis_buf_free(&msg1);
    trellis_buf_free(&msg2);
    trellis_buf_free(&msg3);
    trellis_handshake_free(hs_a);
    trellis_handshake_free(hs_b);
    trellis_identity_destroy(&alice);
    trellis_identity_destroy(&bob);

    return (*out_send && *out_recv) ? 0 : -1;

fail_buf:
    trellis_buf_free(&msg1);
    trellis_buf_free(&msg2);
    trellis_buf_free(&msg3);
fail_hs:
    trellis_handshake_free(hs_a);
    trellis_handshake_free(hs_b);
fail:
    trellis_identity_destroy(&alice);
    trellis_identity_destroy(&bob);
    return -1;
}

static void test_counter_rollback(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    (void)cfg;
    bb_result_t r;
    BB_RESULT_INIT(r, "counter_rollback", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    trellis_ratchet_t *send_r = NULL, *recv_r = NULL;
    if (make_ratchet_pair(&send_r, &recv_r) != 0) {
        r.verdict = BB_SKIP;
        BB_DETAIL(r, "handshake setup failed");
        goto done;
    }

    // Send 10 messages to advance the counter.
    const uint8_t msg[] = "test payload";
    trellis_buf_t ct = {0}, pt = {0};

    for (int i = 0; i < 10; i++) {
        trellis_ratchet_encrypt(send_r, msg, sizeof(msg), &ct);
        trellis_err_t err = trellis_ratchet_decrypt(recv_r, ct.data, ct.len, &pt);
        trellis_buf_free(&ct);
        trellis_buf_free(&pt);
        if (err != TRELLIS_OK) {
            r.verdict = BB_FAIL;
            BB_DETAIL(r, "legitimate msg %d rejected", i);
            goto done;
        }
    }

    // Encrypt message 10 (counter=10), then manually craft one with counter=0.
    trellis_ratchet_encrypt(send_r, msg, sizeof(msg), &ct);

    // Tamper: overwrite counter field (bytes 4-7) with zero.
    if (ct.len >= 8) {
        ct.data[4] = ct.data[5] = ct.data[6] = ct.data[7] = 0;
    }

    trellis_err_t err = trellis_ratchet_decrypt(recv_r, ct.data, ct.len, &pt);
    trellis_buf_free(&ct);
    trellis_buf_free(&pt);

    if (err == TRELLIS_OK) {
        r.verdict = BB_FAIL;
        BB_DETAIL(r, "rolled-back counter accepted (counter=0 after 10)");
    } else {
        r.verdict = BB_PASS;
        BB_DETAIL(r, "rollback rejected: %s", trellis_err_str(err));
    }

    // Verify receiver can still decrypt legitimate messages.
    trellis_ratchet_encrypt(send_r, msg, sizeof(msg), &ct);
    err = trellis_ratchet_decrypt(recv_r, ct.data, ct.len, &pt);
    trellis_buf_free(&ct);
    trellis_buf_free(&pt);
    if (err != TRELLIS_OK && r.verdict == BB_PASS) {
        r.verdict = BB_FAIL;
        BB_DETAIL(r, "chain corrupted after rejected rollback");
    }

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    trellis_ratchet_free(send_r);
    trellis_ratchet_free(recv_r);
    cb(&r, ctx);
}

static void test_counter_large_skip(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    (void)cfg;
    bb_result_t r;
    BB_RESULT_INIT(r, "counter_large_skip", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    trellis_ratchet_t *send_r = NULL, *recv_r = NULL;
    if (make_ratchet_pair(&send_r, &recv_r) != 0) {
        r.verdict = BB_SKIP;
        goto done;
    }

    const uint8_t msg[] = "skip test";
    trellis_buf_t ct = {0}, pt = {0};

    // Send one message so receiver is at counter=1.
    trellis_ratchet_encrypt(send_r, msg, sizeof(msg), &ct);
    trellis_ratchet_decrypt(recv_r, ct.data, ct.len, &pt);
    trellis_buf_free(&ct);
    trellis_buf_free(&pt);

    // Advance sender to counter=5000 without sending to receiver.
    for (int i = 1; i < 5000; i++) {
        trellis_ratchet_encrypt(send_r, msg, sizeof(msg), &ct);
        trellis_buf_free(&ct);
    }

    // Now send message 5000 to receiver (expecting counter=5000, recv is at 1)
    trellis_ratchet_encrypt(send_r, msg, sizeof(msg), &ct);
    trellis_err_t err = trellis_ratchet_decrypt(recv_r, ct.data, ct.len, &pt);
    trellis_buf_free(&ct);
    trellis_buf_free(&pt);

    // MAX_COUNTER_SKIP is 256 in ratchet.c; skip of 4999 should be rejected.
    if (err == TRELLIS_OK) {
        r.verdict = BB_FAIL;
        BB_DETAIL(r, "skip of 4999 accepted (should be > MAX_COUNTER_SKIP=256)");
    } else {
        r.verdict = BB_PASS;
        BB_DETAIL(r, "large skip rejected: %s", trellis_err_str(err));
    }

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    trellis_ratchet_free(send_r);
    trellis_ratchet_free(recv_r);
    cb(&r, ctx);
}

static void test_counter_overflow(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    (void)cfg;
    bb_result_t r;
    BB_RESULT_INIT(r, "counter_overflow", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    trellis_ratchet_t *send_r = NULL, *recv_r = NULL;
    if (make_ratchet_pair(&send_r, &recv_r) != 0) {
        r.verdict = BB_SKIP;
        goto done;
    }

    // Craft a ciphertext with counter near UINT32_MAX.
    const uint8_t msg[] = "overflow";
    trellis_buf_t ct = {0}, pt = {0};
    trellis_ratchet_encrypt(send_r, msg, sizeof(msg), &ct);

    // Tamper: set counter to 0xFFFFFFFE.
    if (ct.len >= 8) {
        ct.data[4] = 0xFF;
        ct.data[5] = 0xFF;
        ct.data[6] = 0xFF;
        ct.data[7] = 0xFE;
    }

    trellis_err_t err = trellis_ratchet_decrypt(recv_r, ct.data, ct.len, &pt);
    trellis_buf_free(&ct);
    trellis_buf_free(&pt);

    // Should reject because skip is massive (0xFFFFFFFE - 0 >> MAX_COUNTER_SKIP)
    if (err == TRELLIS_OK) {
        r.verdict = BB_FAIL;
        BB_DETAIL(r, "near-UINT32_MAX counter accepted");
    } else {
        r.verdict = BB_PASS;
        BB_DETAIL(r, "overflow counter rejected: %s", trellis_err_str(err));
    }

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    trellis_ratchet_free(send_r);
    trellis_ratchet_free(recv_r);
    cb(&r, ctx);
}

static void test_pqc_flag_forgery(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    (void)cfg;
    bb_result_t r;
    BB_RESULT_INIT(r, "pqc_flag_forgery", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    trellis_ratchet_t *send_r = NULL, *recv_r = NULL;
    if (make_ratchet_pair(&send_r, &recv_r) != 0) {
        r.verdict = BB_SKIP;
        goto done;
    }

    const uint8_t msg[] = "pqc forgery";
    trellis_buf_t ct = {0}, pt = {0};

    trellis_ratchet_encrypt(send_r, msg, sizeof(msg), &ct);

    // Tamper: set FLAG_PQC_RATCHET bit in flags (byte 3, bit 0)
    if (ct.len >= 4) {
        ct.data[3] |= 0x01;
    }

    trellis_err_t err = trellis_ratchet_decrypt(recv_r, ct.data, ct.len, &pt);
    trellis_buf_free(&ct);
    trellis_buf_free(&pt);

    if (err == TRELLIS_OK) {
        r.verdict = BB_FAIL;
        BB_DETAIL(r, "forged PQC flag accepted on non-PQC message");
    } else {
        r.verdict = BB_PASS;
        BB_DETAIL(r, "PQC flag forgery rejected: %s", trellis_err_str(err));
    }

    // Verify chain not corrupted.
    trellis_ratchet_encrypt(send_r, msg, sizeof(msg), &ct);
    err = trellis_ratchet_decrypt(recv_r, ct.data, ct.len, &pt);
    trellis_buf_free(&ct);
    trellis_buf_free(&pt);
    if (err != TRELLIS_OK && r.verdict == BB_PASS) {
        r.verdict = BB_FAIL;
        BB_DETAIL(r, "chain corrupted after rejected PQC forgery");
    }

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    trellis_ratchet_free(send_r);
    trellis_ratchet_free(recv_r);
    cb(&r, ctx);
}

static void test_duplicate_counter(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    (void)cfg;
    bb_result_t r;
    BB_RESULT_INIT(r, "duplicate_counter", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    trellis_ratchet_t *send_r = NULL, *recv_r = NULL;
    if (make_ratchet_pair(&send_r, &recv_r) != 0) {
        r.verdict = BB_SKIP;
        goto done;
    }

    const uint8_t msg[] = "replay test";
    trellis_buf_t ct = {0}, pt = {0};

    // Encrypt and decrypt message 0.
    trellis_ratchet_encrypt(send_r, msg, sizeof(msg), &ct);
    trellis_err_t err = trellis_ratchet_decrypt(recv_r, ct.data, ct.len, &pt);
    trellis_buf_free(&pt);
    if (err != TRELLIS_OK) {
        trellis_buf_free(&ct);
        r.verdict = BB_FAIL;
        BB_DETAIL(r, "initial message rejected");
        goto done;
    }

    // Replay the same ciphertext (same counter=0)
    err = trellis_ratchet_decrypt(recv_r, ct.data, ct.len, &pt);
    trellis_buf_free(&ct);
    trellis_buf_free(&pt);

    if (err == TRELLIS_OK) {
        r.verdict = BB_FAIL;
        BB_DETAIL(r, "replayed ciphertext accepted (same counter)");
    } else {
        r.verdict = BB_PASS;
        BB_DETAIL(r, "replay rejected: %s", trellis_err_str(err));
    }

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    trellis_ratchet_free(send_r);
    trellis_ratchet_free(recv_r);
    cb(&r, ctx);
}

static void test_forged_ciphertext(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    (void)cfg;
    bb_result_t r;
    BB_RESULT_INIT(r, "forged_ciphertext", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    trellis_ratchet_t *send_r = NULL, *recv_r = NULL;
    if (make_ratchet_pair(&send_r, &recv_r) != 0) {
        r.verdict = BB_SKIP;
        goto done;
    }

    const uint8_t msg[] = "real payload";
    trellis_buf_t ct = {0}, pt = {0};
    trellis_ratchet_encrypt(send_r, msg, sizeof(msg), &ct);

    // Flip a bit in the encrypted payload.
    if (ct.len > 0)
        ct.data[ct.len - 1] ^= 0x01;

    trellis_err_t err = trellis_ratchet_decrypt(recv_r, ct.data, ct.len, &pt);
    trellis_buf_free(&ct);
    trellis_buf_free(&pt);

    if (err == TRELLIS_OK) {
        r.verdict = BB_FAIL;
        BB_DETAIL(r, "forged ciphertext accepted");
    } else {
        r.verdict = BB_PASS;
    }

    // Verify chain survives the forgery attempt.
    trellis_ratchet_encrypt(send_r, msg, sizeof(msg), &ct);
    err = trellis_ratchet_decrypt(recv_r, ct.data, ct.len, &pt);
    trellis_buf_free(&ct);
    trellis_buf_free(&pt);
    if (err != TRELLIS_OK && r.verdict == BB_PASS) {
        r.verdict = BB_FAIL;
        BB_DETAIL(r, "chain corrupted after forged message");
    }

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    trellis_ratchet_free(send_r);
    trellis_ratchet_free(recv_r);
    cb(&r, ctx);
}

static void test_counter_valid_skip(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    (void)cfg;
    bb_result_t r;
    BB_RESULT_INIT(r, "counter_valid_skip", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    trellis_ratchet_t *send_r = NULL, *recv_r = NULL;
    if (make_ratchet_pair(&send_r, &recv_r) != 0) {
        r.verdict = BB_SKIP;
        goto done;
    }

    const uint8_t msg[] = "skip valid";
    trellis_buf_t ct = {0}, pt = {0};

    // Skip 5 messages (within MAX_COUNTER_SKIP=256)
    for (int i = 0; i < 5; i++) {
        trellis_ratchet_encrypt(send_r, msg, sizeof(msg), &ct);
        trellis_buf_free(&ct);
    }

    // Message 5 should be accepted with skip of 5.
    trellis_ratchet_encrypt(send_r, msg, sizeof(msg), &ct);
    trellis_err_t err = trellis_ratchet_decrypt(recv_r, ct.data, ct.len, &pt);
    trellis_buf_free(&ct);

    if (err != TRELLIS_OK) {
        r.verdict = BB_FAIL;
        BB_DETAIL(r, "valid skip of 5 rejected: %s", trellis_err_str(err));
    } else {
        r.verdict = (memcmp(pt.data, msg, sizeof(msg)) == 0) ? BB_PASS : BB_FAIL;
    }
    trellis_buf_free(&pt);

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    trellis_ratchet_free(send_r);
    trellis_ratchet_free(recv_r);
    cb(&r, ctx);
}

int bb_ratchet_desync_run(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    test_counter_rollback(cfg, cb, ctx);
    test_counter_large_skip(cfg, cb, ctx);
    test_counter_overflow(cfg, cb, ctx);
    test_pqc_flag_forgery(cfg, cb, ctx);
    test_duplicate_counter(cfg, cb, ctx);
    test_forged_ciphertext(cfg, cb, ctx);
    test_counter_valid_skip(cfg, cb, ctx);
    return 0;
}
