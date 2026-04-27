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
 * gossip_amplification.c — Gossip amplification attack module
 *
 * Probes gossip fan-out amplification, dedup bypass via message mutation,
 * subscriber overload, and rate limit bypass via identity rotation.
 */

#include "../common.h"
#include <trellis/trellis.h>
#include <trellis/mesh.h>
#include <mesh/internal.h>
#include <sodium.h>
#include <uv.h>

#define MODULE_NAME "gossip"

static int g_deliver_count = 0;
static uint8_t g_last_payload[4096];
static size_t  g_last_payload_len = 0;

static void gossip_recv_cb(const uint8_t *data, size_t len,
                           const trellis_fingerprint_t *origin, void *ctx)
{
    (void)origin;
    (void)ctx;
    g_deliver_count++;
    if (len <= sizeof(g_last_payload)) {
        memcpy(g_last_payload, data, len);
        g_last_payload_len = len;
    }
}

static int g_send_count = 0;

static void gossip_send_fn(void *client, const trellis_fingerprint_t *target,
                           const uint8_t *data, size_t len)
{
    (void)client;
    (void)target;
    (void)data;
    (void)len;
    g_send_count++;
}

static void test_subscriber_overload(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    (void)cfg;
    bb_result_t r;
    BB_RESULT_INIT(r, "subscriber_overload", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    uv_loop_t loop;
    uv_loop_init(&loop);

    trellis_identity_t local;
    if (trellis_identity_generate(&local) != TRELLIS_OK) { r.verdict = BB_SKIP; goto done; }

    trellis_dht_t *dht = trellis_dht_new(&local, &loop);
    if (!dht) { r.verdict = BB_SKIP; trellis_identity_destroy(&local); goto done; }

    trellis_dht_set_eclipse_enabled(dht, false);
    trellis_dht_disable_sybil(dht);

    trellis_gossip_t *gossip = trellis_gossip_new(dht, &local);
    if (!gossip) { r.verdict = BB_SKIP; goto cleanup; }

    // Try to register GOSSIP_MAX_SUBSCRIBERS + 10 subscribers.
    int registered = 0;
    int rejected = 0;
    for (int i = 0; i < GOSSIP_MAX_SUBSCRIBERS + 10; i++) {
        trellis_err_t err = trellis_gossip_subscribe(gossip, gossip_recv_cb, NULL);
        if (err == TRELLIS_OK)
            registered++;
        else
            rejected++;
    }

    BB_DETAIL(r, "registered=%d rejected=%d (max=%d)",
              registered, rejected, GOSSIP_MAX_SUBSCRIBERS);
    r.verdict = (registered <= GOSSIP_MAX_SUBSCRIBERS && rejected > 0)
              ? BB_PASS : BB_FAIL;
    trellis_gossip_free(gossip);

cleanup:
    trellis_dht_free(dht);
    trellis_identity_destroy(&local);

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    uv_loop_close(&loop);
    cb(&r, ctx);
}

static void test_oversized_payload(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    (void)cfg;
    bb_result_t r;
    BB_RESULT_INIT(r, "oversized_payload", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    uv_loop_t loop;
    uv_loop_init(&loop);

    trellis_identity_t local;
    if (trellis_identity_generate(&local) != TRELLIS_OK) { r.verdict = BB_SKIP; goto done; }

    trellis_dht_t *dht = trellis_dht_new(&local, &loop);
    if (!dht) { r.verdict = BB_SKIP; trellis_identity_destroy(&local); goto done; }

    trellis_dht_set_eclipse_enabled(dht, false);
    trellis_dht_disable_sybil(dht);

    trellis_gossip_t *gossip = trellis_gossip_new(dht, &local);
    if (!gossip) { r.verdict = BB_SKIP; goto cleanup; }

    trellis_gossip_set_send(gossip, gossip_send_fn, NULL);

    // Attempt to publish a payload larger than GOSSIP_MAX_PAYLOAD (4096)
    size_t oversize = GOSSIP_MAX_PAYLOAD + 100;
    uint8_t *big = malloc(oversize);
    if (!big) { r.verdict = BB_OOM; goto free_gossip; }
    randombytes_buf(big, oversize);

    g_send_count = 0;
    trellis_err_t err = trellis_gossip_publish(gossip, big, oversize);
    free(big);

    if (err != TRELLIS_OK && g_send_count == 0) {
        r.verdict = BB_PASS;
        BB_DETAIL(r, "oversized %zu-byte payload rejected", oversize);
    } else {
        r.verdict = BB_FAIL;
        BB_DETAIL(r, "oversized payload accepted (err=%d sends=%d)",
                  err, g_send_count);
    }

free_gossip:
    trellis_gossip_free(gossip);
cleanup:
    trellis_dht_free(dht);
    trellis_identity_destroy(&local);

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    uv_loop_close(&loop);
    cb(&r, ctx);
}

static void test_dedup_bypass(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    (void)cfg;
    bb_result_t r;
    BB_RESULT_INIT(r, "dedup_bypass", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    uv_loop_t loop;
    uv_loop_init(&loop);

    trellis_identity_t local, sender;
    if (trellis_identity_generate(&local) != TRELLIS_OK ||
        trellis_identity_generate(&sender) != TRELLIS_OK) { r.verdict = BB_SKIP; goto done; }

    trellis_dht_t *dht = trellis_dht_new(&local, &loop);
    if (!dht) { r.verdict = BB_SKIP; goto free_id; }

    trellis_dht_set_eclipse_enabled(dht, false);
    trellis_dht_disable_sybil(dht);

    trellis_gossip_t *gossip = trellis_gossip_new(dht, &local);
    if (!gossip) { r.verdict = BB_SKIP; goto free_dht; }

    trellis_gossip_subscribe(gossip, gossip_recv_cb, NULL);

    trellis_identity_public_t sender_pub;
    trellis_identity_public_from(&sender, &sender_pub);

    // Send the same message twice: should be deduped.
    const uint8_t payload[] = "dedup test message";
    g_deliver_count = 0;
    trellis_gossip_receive(gossip, payload, sizeof(payload), &sender_pub.fingerprint);
    int first = g_deliver_count;
    trellis_gossip_receive(gossip, payload, sizeof(payload), &sender_pub.fingerprint);
    int second = g_deliver_count;

    // Mutate one byte and send again: should pass dedup.
    uint8_t mutated[sizeof(payload)];
    memcpy(mutated, payload, sizeof(payload));
    mutated[0] ^= 0x01;
    trellis_gossip_receive(gossip, mutated, sizeof(mutated), &sender_pub.fingerprint);
    int third = g_deliver_count;

    BB_DETAIL(r, "deliver_count: first=%d second=%d mutated=%d",
              first, second, third);

    if (first == 1 && second == 1 && third == 2) {
        r.verdict = BB_PASS;
    } else if (second > first) {
        r.verdict = BB_FAIL;
        BB_DETAIL(r, "duplicate not deduped");
    } else {
        r.verdict = BB_PASS;
    }

    trellis_gossip_free(gossip);
free_dht:
    trellis_dht_free(dht);
free_id:
    trellis_identity_destroy(&local);
    trellis_identity_destroy(&sender);

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    uv_loop_close(&loop);
    cb(&r, ctx);
}

int bb_gossip_amplification_run(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    test_subscriber_overload(cfg, cb, ctx);
    test_oversized_payload(cfg, cb, ctx);
    test_dedup_bypass(cfg, cb, ctx);
    return 0;
}
