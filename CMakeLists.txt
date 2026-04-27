add_executable(bloom-breaker
    src/main.c
    src/attacks/handshake_torture.c
    src/attacks/ratchet_desync.c
    src/attacks/dht_adversary.c
    src/attacks/gossip_amplification.c
    src/attacks/morph_fingerprint.c
    src/attacks/treekem_attacks.c
    src/attacks/greenhouse_probe.c
    src/harness/resource_monitor.c
    src/reporting/results.c
)

target_include_directories(bloom-breaker PRIVATE
    src
    ${CMAKE_SOURCE_DIR}/libtrellis/src
)

target_link_libraries(bloom-breaker PRIVATE trellis uv_a)

set_target_properties(bloom-breaker PROPERTIES
    OUTPUT_NAME bloom-breaker
    C_STANDARD 11
)
