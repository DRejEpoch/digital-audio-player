# tone.c: sine generator from stage 1, kept for sink tests (unused by main now).
set(srcs "main.c" "player.c" "decoder.c" "dec_mp3.c" "dec_flac.c" "audio_sink_null.c" "tone.c")
# esp_driver_dac and usb are required on every target: dependencies are resolved before sdkconfig is
# loaded, so they can't depend on CONFIG_ values. On chips without a DAC it builds nothing.
set(requires esp_driver_dac esp_driver_gpio esp_timer usb minimp3 dr_flac)

# The built-in DAC sink exists only on chips with a DAC (the original ESP32, not the S3).
if(CONFIG_SOC_DAC_SUPPORTED)
    list(APPEND srcs "audio_sink_dac.c")
endif()
# USB host (for the RU3) exists only on chips with a USB OTG port, such as the S3.
if(CONFIG_SOC_USB_OTG_SUPPORTED)
    list(APPEND srcs "usb_probe.c")
endif()

idf_component_register(
    SRCS ${srcs}
    INCLUDE_DIRS "."
    REQUIRES ${requires}
    # Links the clips into the app binary as _binary_<name>_start/_end.
    # Temporary: replaced by files on the SD card once the breakout arrives.
    EMBED_FILES "assets/test.mp3" "assets/test16_44k.flac" "assets/test24_48k.flac"
)
