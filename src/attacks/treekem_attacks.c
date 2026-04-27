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
 * treekem_attacks.c — TreeKEM group attack module
 *
 * Probes TreeKEM for rapid churn handling, max capacity enforcement,
 * stale secret persistence, and malformed commit processing.
 */

#include "../common.h"

#include <trellis/trellis.h>
#include <trellis/crypto.h>
#include <sodium.h>

#define MODULE_NAME "treekem"

static void test_rapid_churn(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    bb_result_t r;
    BB_RESULT_INIT(r, "rapid_churn", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    uint32_t cycles = cfg->iterations > 0 ? cfg->iterations : 200;

    trellis_identity_t creator;
    if (trellis_identity_generate(&creator) != TRELLIS_OK) { r.verdict = BB_SKIP; goto done; }

    trellis_treekem_t *tk = trellis_treekem_new(&creator);
    if (!tk) { r.verdict = BB_SKIP; trellis_identity_destroy(&creator); goto done; }

    int add_ok = 0, remove_ok = 0, add_fail = 0, remove_fail = 0;

    for (uint32_t i = 0; i < cycles; i++) {
        trellis_identity_t member;
        if (trellis_identity_generate(&member) != TRELLIS_OK) continue;

        trellis_identity_public_t pub;
        trellis_identity_public_from(&member, &pub);
        trellis_buf_t commit = {0};

        trellis_err_t err = trellis_treekem_add_member(tk, &pub, &commit);
        trellis_buf_free(&commit);
        if (err == TRELLIS_OK)
            add_ok++;
        else
            add_fail++;

        // Immediately remove.
        err = trellis_treekem_remove_member(tk, &pub.fingerprint, &commit);
        trellis_buf_free(&commit);
        if (err == TRELLIS_OK)
            remove_ok++;
        else
            remove_fail++;

        trellis_identity_destroy(&member);
    }

    // Verify epoch secret still derivable.
    uint8_t secret[32];
    trellis_err_t err = trellis_treekem_epoch_secret(tk, secret);

    BB_DETAIL(r, "add=%d/%d remove=%d/%d epoch_secret=%s",
              add_ok, add_ok + add_fail, remove_ok, remove_ok + remove_fail,
              err == TRELLIS_OK ? "ok" : "fail");

    r.verdict = (err == TRELLIS_OK) ? BB_PASS : BB_FAIL;

    trellis_treekem_free(tk);
    trellis_identity_destroy(&creator);

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    cb(&r, ctx);
}

static void test_max_capacity(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    (void)cfg;
    bb_result_t r;
    BB_RESULT_INIT(r, "max_capacity", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    trellis_identity_t creator;
    if (trellis_identity_generate(&creator) != TRELLIS_OK) { r.verdict = BB_SKIP; goto done; }

    trellis_treekem_t *tk = trellis_treekem_new(&creator);
    if (!tk) { r.verdict = BB_SKIP; trellis_identity_destroy(&creator); goto done; }

    int added = 0;
    // Tree max is 1024 members per treekem.c.
    for (int i = 0; i < 1100; i++) {
        trellis_identity_t member;
        if (trellis_identity_generate(&member) != TRELLIS_OK) break;

        trellis_identity_public_t pub;
        trellis_identity_public_from(&member, &pub);
        trellis_buf_t commit = {0};

        trellis_err_t err = trellis_treekem_add_member(tk, &pub, &commit);
        trellis_buf_free(&commit);
        trellis_identity_destroy(&member);

        if (err == TRELLIS_OK)
            added++;
        else
            break;
    }

    BB_DETAIL(r, "added %d members (cap=1024), count=%zu",
              added, trellis_treekem_member_count(tk));

    // Should cap at 1024 or some reasonable limit.
    r.verdict = (added <= 1024) ? BB_PASS : BB_FAIL;

    trellis_treekem_free(tk);
    trellis_identity_destroy(&creator);

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    cb(&r, ctx);
}

static void test_malformed_commit(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    (void)cfg;
    bb_result_t r;
    BB_RESULT_INIT(r, "malformed_commit", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    trellis_identity_t creator;
    if (trellis_identity_generate(&creator) != TRELLIS_OK) { r.verdict = BB_SKIP; goto done; }

    trellis_treekem_t *tk = trellis_treekem_new(&creator);
    if (!tk) { r.verdict = BB_SKIP; trellis_identity_destroy(&creator); goto done; }

    int rejected = 0;
    int tested = 0;

    // Various malformed commits.
    uint8_t garbage[256];
    randombytes_buf(garbage, sizeof(garbage));

    // Empty
    tested++;
    if (trellis_treekem_process_commit(tk, NULL, 0) != TRELLIS_OK)
        rejected++;

    // Short garbage.
    tested++;
    if (trellis_treekem_process_commit(tk, garbage, 1) != TRELLIS_OK)
        rejected++;

    // Medium garbage.
    tested++;
    if (trellis_treekem_process_commit(tk, garbage, 64) != TRELLIS_OK)
        rejected++;

    // Full garbage.
    tested++;
    if (trellis_treekem_process_commit(tk, garbage, 256) != TRELLIS_OK)
        rejected++;

    // Verify tree still functional.
    uint8_t secret[32];
    trellis_err_t err = trellis_treekem_epoch_secret(tk, secret);

    BB_DETAIL(r, "rejected %d/%d malformed, epoch_secret=%s",
              rejected, tested, err == TRELLIS_OK ? "ok" : "fail");

    r.verdict = (rejected == tested && err == TRELLIS_OK) ? BB_PASS : BB_FAIL;

    trellis_treekem_free(tk);
    trellis_identity_destroy(&creator);

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    cb(&r, ctx);
}

static void test_stale_secrets(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    (void)cfg;
    bb_result_t r;
    BB_RESULT_INIT(r, "stale_secrets", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    trellis_identity_t creator, member;
    if (trellis_identity_generate(&creator) != TRELLIS_OK ||
        trellis_identity_generate(&member) != TRELLIS_OK) { r.verdict = BB_SKIP; goto done; }

    trellis_treekem_t *tk = trellis_treekem_new(&creator);
    if (!tk) { r.verdict = BB_SKIP; goto done; }

    trellis_identity_public_t pub;
    trellis_identity_public_from(&member, &pub);
    trellis_buf_t commit = {0};

    // Add member.
    trellis_treekem_add_member(tk, &pub, &commit);
    trellis_buf_free(&commit);

    // Get epoch secret with member.
    uint8_t secret_before[32];
    trellis_treekem_epoch_secret(tk, secret_before);

    // Remove member.
    trellis_treekem_remove_member(tk, &pub.fingerprint, &commit);
    trellis_buf_free(&commit);

    // Epoch secret must change after removal.
    uint8_t secret_after[32];
    trellis_treekem_epoch_secret(tk, secret_after);

    if (memcmp(secret_before, secret_after, 32) != 0) {
        r.verdict = BB_PASS;
        BB_DETAIL(r, "epoch secret rotated after member removal");
    } else {
        r.verdict = BB_FAIL;
        BB_DETAIL(r, "epoch secret unchanged after member removal");
    }

    trellis_treekem_free(tk);

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    trellis_identity_destroy(&creator);
    trellis_identity_destroy(&member);
    cb(&r, ctx);
}

int bb_treekem_attacks_run(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    test_rapid_churn(cfg, cb, ctx);
    test_max_capacity(cfg, cb, ctx);
    test_malformed_commit(cfg, cb, ctx);
    test_stale_secrets(cfg, cb, ctx);
    return 0;
}
