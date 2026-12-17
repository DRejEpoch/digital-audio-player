/**
 * @file usb_probe.h
 * @brief USB host probe: enumerates whatever is plugged into the S3's USB port and logs what
 *        it is, decoding USB Audio Class descriptors (UAC1 and UAC2).
 *
 * Step 1 of the RU3 go/no-go test (DESIGN.md §8): proves the RU3 gets power and enumerates,
 * and shows the formats, sample rates and sync mode it offers at full speed, which decide how
 * the USB audio sink must be written.
 */
#pragma once

#include "esp_err.h"

/**
 * @brief Install the USB host library on the S3's OTG port (GPIO19 D-, GPIO20 D+) and start
 *        the tasks that log every device connected or removed.
 *
 * Takes over GPIO19/20: the native USB-Serial/JTAG port stops working, so flash and log
 * through the UART port.
 *
 * @return ESP_OK; ESP_ERR_NO_MEM if a task couldn't be created; or the error from
 *         usb_host_install().
 */
esp_err_t usb_probe_start(void);
