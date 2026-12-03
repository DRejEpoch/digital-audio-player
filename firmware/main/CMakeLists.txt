idf_component_register(
    # tone.c: sine generator from stage 1, kept for sink tests (unused by main now)
    SRCS "main.c" "player.c" "decoder.c" "dec_mp3.c" "dec_flac.c"
         "audio_sink_dac.c" "tone.c"
    INCLUDE_DIRS "."
    REQUIRES esp_driver_dac esp_driver_gpio esp_timer minimp3 dr_flac
    # Links the clips into the app binary as _binary_<name>_start/_end.
    # Temporary: replaced by files on the SD card once the breakout arrives.
    EMBED_FILES "assets/test.mp3" "assets/test16_44k.flac" "assets/test24_48k.flac"
)
