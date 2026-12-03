idf_component_register(
    # tone.c: sine generator from stage 1, kept for sink tests (unused by main now)
    SRCS "main.c" "audio_sink_dac.c" "tone.c" "mp3_player.c"
    INCLUDE_DIRS "."
    REQUIRES esp_driver_dac esp_driver_gpio esp_timer minimp3
    # Links the clip into the app binary as _binary_test_mp3_start/_end.
    # Temporary: replaced by files on the SD card once the breakout arrives.
    EMBED_FILES "assets/test.mp3"
)
