/**
 * @file usb_probe.c
 * @brief USB host probe: logs each connected device and decodes its audio descriptors.
 *
 * Two tasks, following ESP-IDF's usb_host_lib example:
 *  - usb_lib: runs the host library's event loop (port, enumeration);
 *  - usb_probe: a host-library client. On a new device it opens it, logs the device and
 *    configuration descriptors (decoding Audio Class ones), asks UAC2 clock sources for
 *    their sample-rate ranges, then closes it.
 *
 * Descriptor layouts: USB Audio Class 1.0 (audio10.pdf) and 2.0 (Audio20 final.pdf).
 */
#include "usb_probe.h"

#include <stdbool.h>
#include <string.h>

#include "esp_intr_alloc.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "usb/usb_host.h"

static const char *TAG = "usb";

/* Descriptor types and Audio Class codes used below. */
#define DESC_INTERFACE    0x04
#define DESC_ENDPOINT     0x05
#define DESC_CS_INTERFACE 0x24
#define CLASS_AUDIO       0x01
#define SUBCLASS_CONTROL  0x01
#define SUBCLASS_STREAM   0x02

/* Class-specific interface descriptor subtypes. */
#define AC_HEADER          0x01
#define AC_INPUT_TERMINAL  0x02
#define AC_OUTPUT_TERMINAL 0x03
#define AC_CLOCK_SOURCE    0x0A /**< UAC2 only. */
#define AS_GENERAL         0x01
#define AS_FORMAT_TYPE     0x02

#define RANGE_MAX_SUBRANGES 16 /**< Sample-rate subranges read per clock source. */

static usb_host_client_handle_t s_client;
static uint8_t s_new_addr;        /**< Address of a newly connected device; 0 if none. */
static usb_device_handle_t s_dev; /**< Device being probed; NULL otherwise. */
static volatile bool s_xfer_done; /**< Set by the control-transfer callback. */

static void client_event_cb(const usb_host_client_event_msg_t *msg, void *arg)
{
    if (msg->event == USB_HOST_CLIENT_EVENT_NEW_DEV) {
        s_new_addr = msg->new_dev.address;
    } else if (msg->event == USB_HOST_CLIENT_EVENT_DEV_GONE) {
        ESP_LOGW(TAG, "device removed");
    }
}

static void xfer_cb(usb_transfer_t *xfer)
{
    s_xfer_done = true;
}

/** @brief Log a USB string descriptor (UTF-16LE), keeping only its ASCII characters. */
static void log_string(const char *what, const usb_str_desc_t *s)
{
    char buf[64];
    size_t n = 0;
    if (s) {
        size_t chars = (s->bLength - 2) / 2;
        for (size_t i = 0; i < chars && n < sizeof(buf) - 1; i++) {
            uint16_t c = s->wData[i];
            buf[n++] = c < 0x80 ? (char)c : '?';
        }
    }
    buf[n] = '\0';
    ESP_LOGI(TAG, "  %-12s %s", what, n ? buf : "(none)");
}

static uint32_t le24(const uint8_t *p)
{
    return p[0] | (p[1] << 8) | ((uint32_t)p[2] << 16);
}

static uint32_t le32(const uint8_t *p)
{
    return le24(p) | ((uint32_t)p[3] << 24);
}

/**
 * @brief Ask a UAC2 clock source for its supported sample rates (a RANGE request on the
 *        sampling-frequency control) and log them.
 *
 * UAC2 devices, unlike UAC1, don't list their rates in the descriptors.
 */
static void log_uac2_rates(uint8_t clock_id, uint8_t ac_interface)
{
    const uint16_t w_length = 2 + (12 * RANGE_MAX_SUBRANGES);
    usb_transfer_t *xfer;
    if (usb_host_transfer_alloc(sizeof(usb_setup_packet_t) + w_length, 0, &xfer) != ESP_OK) {
        ESP_LOGE(TAG, "no memory for control transfer");
        return;
    }
    usb_setup_packet_t *setup = (usb_setup_packet_t *)xfer->data_buffer;
    setup->bmRequestType = 0xA1;  // device-to-host, class request, to an interface
    setup->bRequest = 0x02;       // RANGE
    setup->wValue = 0x01 << 8;    // CS_SAM_FREQ_CONTROL, channel 0
    setup->wIndex = (clock_id << 8) | ac_interface;
    setup->wLength = w_length;
    xfer->num_bytes = (int)(sizeof(usb_setup_packet_t) + w_length);
    xfer->device_handle = s_dev;
    xfer->bEndpointAddress = 0;
    xfer->callback = xfer_cb;
    xfer->timeout_ms = 1000;

    s_xfer_done = false;
    esp_err_t err = usb_host_transfer_submit_control(s_client, xfer);
    // The callback runs inside usb_host_client_handle_events(), so pump events until it does.
    for (int i = 0; err == ESP_OK && !s_xfer_done && i < 100; i++) {
        usb_host_client_handle_events(s_client, pdMS_TO_TICKS(10));
    }
    if (err != ESP_OK || !s_xfer_done || xfer->status != USB_TRANSFER_STATUS_COMPLETED) {
        ESP_LOGW(TAG, "    clock %u: RANGE request failed (err %s, status %d)", clock_id,
                 esp_err_to_name(err), s_xfer_done ? (int)xfer->status : -1);
    } else {
        const uint8_t *d = xfer->data_buffer + sizeof(usb_setup_packet_t);
        int got = xfer->actual_num_bytes - (int)sizeof(usb_setup_packet_t);
        int n = got >= 2 ? (d[0] | (d[1] << 8)) : 0;
        for (int i = 0; i < n && 2 + (12 * (i + 1)) <= got; i++) {
            const uint8_t *r = d + 2 + (12 * i);
            ESP_LOGI(TAG, "    clock %u rate: %lu..%lu Hz step %lu", clock_id,
                     (unsigned long)le32(r), (unsigned long)le32(r + 4),
                     (unsigned long)le32(r + 8));
        }
    }
    usb_host_transfer_free(xfer);
}

/**
 * @brief Walk the configuration descriptor and log interfaces, endpoints and the Audio Class
 *        descriptors that matter for streaming.
 */
static void log_config(const usb_config_desc_t *cfg)
{
    static const char *const sync_names[] = {"none", "async", "adaptive", "sync"};
    static const char *const usage_names[] = {"data", "feedback", "implicit-fb", "?"};

    ESP_LOGI(TAG, "config %u: %u interfaces, %u bytes, max power %u mA", cfg->bConfigurationValue,
             cfg->bNumInterfaces, cfg->wTotalLength, cfg->bMaxPower * 2);

    const uint8_t *p = (const uint8_t *)cfg;
    uint8_t subclass = 0;  // of the current interface
    uint8_t ac_interface = 0;
    bool uac2 = false;
    uint8_t clocks[8];
    size_t n_clocks = 0;

    for (int off = 0; off + 2 <= cfg->wTotalLength && p[off] >= 2; off += p[off]) {
        const uint8_t *d = p + off;
        uint8_t len = d[0];
        if (d[1] == DESC_INTERFACE && len >= 9) {
            subclass = d[5] == CLASS_AUDIO ? d[6] : 0;
            if (subclass == SUBCLASS_CONTROL) {
                ac_interface = d[2];
            }
            ESP_LOGI(TAG, " interface %u alt %u: class 0x%02x/%02x proto 0x%02x, %u endpoints",
                     d[2], d[3], d[5], d[6], d[7], d[4]);
        } else if (d[1] == DESC_ENDPOINT && len >= 7) {
            uint8_t attr = d[3];
            ESP_LOGI(TAG, "  endpoint 0x%02x %s: %s, %s, %s, max %u bytes, interval %u", d[2],
                     (d[2] & 0x80) ? "IN" : "OUT",
                     (attr & 3) == 1   ? "isochronous"
                     : (attr & 3) == 2 ? "bulk"
                                       : "interrupt",
                     sync_names[(attr >> 2) & 3], usage_names[(attr >> 4) & 3], d[4] | (d[5] << 8),
                     d[6]);
        } else if (d[1] == DESC_CS_INTERFACE && subclass == SUBCLASS_CONTROL && len >= 3) {
            if (d[2] == AC_HEADER && len >= 5) {
                uac2 = d[4] >= 0x02;
                ESP_LOGI(TAG, "  Audio Class %u.0 (bcdADC 0x%02x%02x)", uac2 ? 2 : 1, d[4], d[3]);
            } else if (d[2] == AC_CLOCK_SOURCE && uac2 && len >= 5) {
                static const char *const kind_names[] = {
                    "external",
                    "internal fixed",
                    "internal variable",
                    "internal programmable",
                };
                ESP_LOGI(TAG, "  clock source %u: %s", d[3], kind_names[d[4] & 3]);
                if (n_clocks < sizeof(clocks)) {
                    clocks[n_clocks++] = d[3];
                }
            } else if ((d[2] == AC_INPUT_TERMINAL || d[2] == AC_OUTPUT_TERMINAL) && len >= 6) {
                ESP_LOGI(TAG, "  %s terminal %u: type 0x%04x",
                         d[2] == AC_INPUT_TERMINAL ? "input" : "output", d[3], d[4] | (d[5] << 8));
            }
        } else if (d[1] == DESC_CS_INTERFACE && subclass == SUBCLASS_STREAM && len >= 3) {
            if (d[2] == AS_GENERAL && uac2 && len >= 11) {
                ESP_LOGI(TAG, "  stream: terminal %u, %u channels, formats 0x%08lx", d[3], d[10],
                         (unsigned long)le32(d + 6));
            } else if (d[2] == AS_GENERAL && !uac2 && len >= 7) {
                ESP_LOGI(TAG, "  stream: terminal %u, format tag 0x%04x", d[3], d[5] | (d[6] << 8));
            } else if (d[2] == AS_FORMAT_TYPE && uac2 && len >= 6) {
                ESP_LOGI(TAG, "  format type %u: %u-byte slots, %u-bit", d[3], d[4], d[5]);
            } else if (d[2] == AS_FORMAT_TYPE && !uac2 && len >= 8) {
                ESP_LOGI(TAG, "  format type %u: %u ch, %u-byte slots, %u-bit", d[3], d[4], d[5],
                         d[6]);
                uint8_t n = d[7];
                if (n == 0 && len >= 14) {
                    ESP_LOGI(TAG, "   rates: %lu..%lu Hz", (unsigned long)le24(d + 8),
                             (unsigned long)le24(d + 11));
                }
                for (uint8_t i = 0; i < n && 8 + (3 * (i + 1)) <= len; i++) {
                    ESP_LOGI(TAG, "   rate: %lu Hz", (unsigned long)le24(d + 8 + (3 * i)));
                }
            }
        }
    }

    for (size_t i = 0; i < n_clocks; i++) {
        log_uac2_rates(clocks[i], ac_interface);
    }
}

/** @brief Open the device at @p addr, log everything about it, and close it again. */
static void probe_device(uint8_t addr)
{
    if (usb_host_device_open(s_client, addr, &s_dev) != ESP_OK) {
        ESP_LOGE(TAG, "could not open device at address %u", addr);
        return;
    }
    usb_device_info_t info;
    const usb_device_desc_t *dev;
    const usb_config_desc_t *cfg;
    if (usb_host_device_info(s_dev, &info) == ESP_OK &&
        usb_host_get_device_descriptor(s_dev, &dev) == ESP_OK &&
        usb_host_get_active_config_descriptor(s_dev, &cfg) == ESP_OK) {
        ESP_LOGI(TAG, "=== device connected: %04x:%04x, USB %x.%02x, %s speed ===", dev->idVendor,
                 dev->idProduct, dev->bcdUSB >> 8, dev->bcdUSB & 0xFF,
                 info.speed == USB_SPEED_LOW ? "low" : "full");
        log_string("manufacturer", info.str_desc_manufacturer);
        log_string("product", info.str_desc_product);
        log_string("serial", info.str_desc_serial_num);
        log_config(cfg);
        ESP_LOGI(TAG, "=== end of device ===");
    } else {
        ESP_LOGE(TAG, "could not read descriptors");
    }
    usb_host_device_close(s_client, s_dev);
    s_dev = NULL;
}

static void probe_task(void *arg)
{
    for (;;) {
        usb_host_client_handle_events(s_client, portMAX_DELAY);
        if (s_new_addr) {
            uint8_t addr = s_new_addr;
            s_new_addr = 0;
            probe_device(addr);
        }
    }
}

static void lib_task(void *arg)
{
    for (;;) {
        uint32_t flags;
        usb_host_lib_handle_events(portMAX_DELAY, &flags);
    }
}

esp_err_t usb_probe_start(void)
{
    const usb_host_config_t host = {
        .skip_phy_setup = false,
        .intr_flags = ESP_INTR_FLAG_LEVEL1,
    };
    esp_err_t err = usb_host_install(&host);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "usb_host_install failed: %s", esp_err_to_name(err));
        return err;
    }
    if (xTaskCreatePinnedToCore(lib_task, "usb_lib", 4096, NULL, 6, NULL, 0) != pdPASS) {
        return ESP_ERR_NO_MEM;
    }

    const usb_host_client_config_t client = {
        .is_synchronous = false,
        .max_num_event_msg = 5,
        .async = {.client_event_callback = client_event_cb, .callback_arg = NULL},
    };
    err = usb_host_client_register(&client, &s_client);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "client_register failed: %s", esp_err_to_name(err));
        return err;
    }
    if (xTaskCreatePinnedToCore(probe_task, "usb_probe", 4096, NULL, 5, NULL, 0) != pdPASS) {
        return ESP_ERR_NO_MEM;
    }
    ESP_LOGI(TAG, "USB host ready on GPIO19/20; waiting for a device");
    return ESP_OK;
}
