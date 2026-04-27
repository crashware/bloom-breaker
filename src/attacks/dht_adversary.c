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
 * dht_adversary.c — DHT/dedup exhaustion attack module
 *
 * Probes DHT map capacity limits, dedup set overflow, k-bucket subnet
 * stuffing, and eclipse detection triggering.
 */

#include "../common.h"
#include <trellis/trellis.h>
#include <trellis/crypto.h>
#include <trellis/mesh.h>
#include <mesh/internal.h>
#include <sodium.h>
#include <uv.h>

#define MODULE_NAME "dht"

static void test_dht_map_exhaust(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    (void)cfg;
    bb_result_t r;
    BB_RESULT_INIT(r, "dht_map_exhaust", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    dht_map_t map;
    if (dht_map_init(&map, DHT_MAP_INIT_CAP) != 0) {
        r.verdict = BB_SKIP;
        goto done;
    }

    int inserted = 0;
    int rejected = 0;
    // Try to insert DHT_MAP_MAX_ENTRIES + 1000 entries.
    uint32_t target = DHT_MAP_MAX_ENTRIES + 1000;

    for (uint32_t i = 0; i < target; i++) {
        uint8_t key[32];
        uint8_t val[64];
        randombytes_buf(key, sizeof(key));
        randombytes_buf(val, sizeof(val));

        int rc = dht_map_put(&map, key, sizeof(key), val, sizeof(val));
        if (rc == 0)
            inserted++;
        else
            rejected++;
    }

    dht_map_destroy(&map);

    BB_DETAIL(r, "inserted=%d rejected=%d (max=%d)", inserted, rejected,
              DHT_MAP_MAX_ENTRIES);

    if (inserted <= (int)DHT_MAP_MAX_ENTRIES && rejected > 0) {
        r.verdict = BB_PASS;
    } else {
        r.verdict = BB_FAIL;
        BB_DETAIL(r, "exceeded max entries: inserted=%d", inserted);
    }

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    cb(&r, ctx);
}

static void test_dedup_exhaust(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    (void)cfg;
    bb_result_t r;
    BB_RESULT_INIT(r, "dedup_set_exhaust", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    dedup_set_t ds;
    if (dedup_set_init(&ds, DEDUP_SET_INIT_CAP) != 0) {
        r.verdict = BB_SKIP;
        goto done;
    }

    int inserted = 0;
    int rejected = 0;
    uint32_t target = DEDUP_SET_MAX_CAP + 1000;

    for (uint32_t i = 0; i < target; i++) {
        uint8_t digest[32];
        randombytes_buf(digest, sizeof(digest));

        int rc = dedup_set_insert(&ds, digest);
        if (rc == 0)
            inserted++;
        else
            rejected++;
    }

    size_t rss_after_fill = bb_get_rss();
    dedup_set_destroy(&ds);

    size_t growth = (rss_after_fill > r.rss_before)
                  ? rss_after_fill - r.rss_before : 0;

    BB_DETAIL(r, "inserted=%d rejected=%d (max_cap=%d) RSS+%zuKB",
              inserted, rejected, DEDUP_SET_MAX_CAP, growth / 1024);

    if (inserted <= (int)DEDUP_SET_MAX_CAP && rejected > 0) {
        r.verdict = BB_PASS;
    } else {
        r.verdict = BB_FAIL;
    }

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    cb(&r, ctx);
}

static void test_subnet_stuffing(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    (void)cfg;
    bb_result_t r;
    BB_RESULT_INIT(r, "subnet_stuffing", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    uv_loop_t loop;
    uv_loop_init(&loop);

    trellis_identity_t local;
    if (trellis_identity_generate(&local) != TRELLIS_OK) { r.verdict = BB_SKIP; goto done; }

    trellis_dht_t *dht = trellis_dht_new(&local, &loop);
    if (!dht) {
        r.verdict = BB_SKIP;
        trellis_identity_destroy(&local);
        goto done;
    }

    trellis_dht_set_eclipse_enabled(dht, false);
    trellis_dht_disable_sybil(dht);

    // Generate 20 peers from the same /16 subnet (10.1.x.x)
    int added = 0;
    int rate_limited = 0;
    for (int i = 0; i < 20; i++) {
        trellis_identity_t id;
        if (trellis_identity_generate(&id) != TRELLIS_OK) continue;

        trellis_peer_info_t peer;
        memset(&peer, 0, sizeof(peer));
        trellis_identity_public_t pub;
        trellis_identity_public_from(&id, &pub);
        peer.identity = pub;
        peer.fingerprint = pub.fingerprint;
        snprintf(peer.addr, sizeof(peer.addr), "10.1.%d.%d:9100", i / 256, i % 256);
        peer.last_seen = trellis_now_ms();
        peer.first_seen = trellis_now_ms();

        trellis_err_t err = trellis_dht_add_peer(dht, &peer);
        if (err == TRELLIS_OK)
            added++;
        else if (err == TRELLIS_ERR_LIMIT_EXCEEDED || err == TRELLIS_ERR_RATE_LIMITED)
            rate_limited++;

        trellis_identity_destroy(&id);
    }

    BB_DETAIL(r, "same-subnet: added=%d rate_limited=%d (max_per_subnet=%d)",
              added, rate_limited, KBUCKET_MAX_PER_SUBNET);

    /*
     * KBUCKET_MAX_PER_SUBNET is 3; we may add more than 3 if peers land in
     * different buckets, but within any single bucket the cap should hold.
     * Rate-limited count proves the defense is engaged.
     */
    r.verdict = (rate_limited > 0) ? BB_PASS : BB_FAIL;

    trellis_dht_free(dht);
    trellis_identity_destroy(&local);

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    uv_loop_close(&loop);
    cb(&r, ctx);
}

static bool g_eclipse_fired = false;
static void eclipse_cb(trellis_dht_t *dht, void *ctx)
{
    (void)dht;
    (void)ctx;
    g_eclipse_fired = true;
}

static void test_eclipse_detection(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    (void)cfg;
    bb_result_t r;
    BB_RESULT_INIT(r, "eclipse_detection", MODULE_NAME);
    r.rss_before = bb_get_rss();
    double t0 = bb_now_ms();

    uv_loop_t loop;
    uv_loop_init(&loop);

    trellis_identity_t local;
    if (trellis_identity_generate(&local) != TRELLIS_OK) { r.verdict = BB_SKIP; goto done; }

    trellis_dht_t *dht = trellis_dht_new(&local, &loop);
    if (!dht) { r.verdict = BB_SKIP; trellis_identity_destroy(&local); goto done; }

    trellis_dht_disable_sybil(dht);
    trellis_dht_set_eclipse_enabled(dht, true);
    g_eclipse_fired = false;
    trellis_dht_set_eclipse_cb(dht, eclipse_cb, NULL);

    // Fill sibling table with peers all from same /16 (attack pattern)
    for (int i = 0; i < TRELLIS_DHT_K + 5; i++) {
        trellis_identity_t id;
        if (trellis_identity_generate(&id) != TRELLIS_OK) continue;

        trellis_peer_info_t peer;
        memset(&peer, 0, sizeof(peer));
        trellis_identity_public_t pub;
        trellis_identity_public_from(&id, &pub);
        peer.identity = pub;
        peer.fingerprint = pub.fingerprint;
        snprintf(peer.addr, sizeof(peer.addr), "192.168.1.%d:9100", i + 1);
        peer.last_seen = trellis_now_ms();
        peer.first_seen = trellis_now_ms();

        trellis_dht_add_peer(dht, &peer);
        trellis_identity_destroy(&id);
    }

    trellis_dht_check_eclipse(dht);

    BB_DETAIL(r, "eclipse_fired=%d eclipse_detected=%d",
              g_eclipse_fired, trellis_dht_eclipse_detected(dht));

    r.verdict = (g_eclipse_fired || trellis_dht_eclipse_detected(dht))
              ? BB_PASS : BB_FAIL;

    trellis_dht_free(dht);
    trellis_identity_destroy(&local);

done:
    r.elapsed_ms = bb_now_ms() - t0;
    r.rss_after = bb_get_rss();
    uv_loop_close(&loop);
    cb(&r, ctx);
}

int bb_dht_adversary_run(const bb_config_t *cfg, bb_result_cb cb, void *ctx)
{
    test_dht_map_exhaust(cfg, cb, ctx);
    test_dedup_exhaust(cfg, cb, ctx);
    test_subnet_stuffing(cfg, cb, ctx);
    test_eclipse_detection(cfg, cb, ctx);
    return 0;
}
