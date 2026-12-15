#include <stdio.h>
#include <string.h>

#include "FreeRTOS.h"
#include "task.h"
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"

#include "lwip/pbuf.h"
#include "lwip/tcp.h"
#include "lwip/netif.h"
#include "lwip/ip4_addr.h"

// ---------------------------------------------------------------------------
// Configuration
// ---------------------------------------------------------------------------
#ifndef WIFI_SSID
#define WIFI_SSID     "enter wifi ssid here"
#endif
#ifndef WIFI_PASSWORD
#define WIFI_PASSWORD "enter password here"
#endif

#define HTTP_PORT 80

// Define Trig and Echo pins:
#define ECHO_PIN1 2
#define TRIG_PIN1 3
#define ECHO_PIN2 6
#define TRIG_PIN2 7

// A spot counts as occupied when something is closer than this (cm)
#define OCCUPIED_CM 15

// ---------------------------------------------------------------------------
// Shared occupancy flags (written by ultrasonic task on core 1,
// read by the HTTP server on core 0). 32-bit reads/writes are atomic.
//   1 = occupied, 0 = free
// ---------------------------------------------------------------------------
static volatile int spot1_occupancy = 0;
static volatile int spot2_occupancy = 0;

// ---------------------------------------------------------------------------
// Ultrasonic sensors
// ---------------------------------------------------------------------------
static int64_t measure_us(int pin) {
    absolute_time_t t0 = get_absolute_time();
    while (!gpio_get(pin)) {
        if (absolute_time_diff_us(t0, get_absolute_time()) > 30000) {
            return -1;  // never went high
        }
    }
    absolute_time_t start = get_absolute_time();
    while (gpio_get(pin)) {
        if (absolute_time_diff_us(start, get_absolute_time()) > 30000) {
            return -2;  // never went low
        }
    }
    return absolute_time_diff_us(start, get_absolute_time());
}

// Fire one sensor, measure it, and update its occupancy flag.
// On a failed reading the previous value is kept.
static void update_spot(uint trig, uint echo, volatile int *occupancy) {
    gpio_put(trig, 0);
    sleep_us(2);
    gpio_put(trig, 1);
    sleep_us(10);
    gpio_put(trig, 0);

    int64_t duration = measure_us(echo);
    if (duration >= 0) {
        int32_t cm = (int32_t)(duration / 58);
        *occupancy = (cm < OCCUPIED_CM) ? 1 : 0;
    }
}

void ultrasonic_task(void *params) {
    sleep_ms(50);   // give the sensors time to start up

    gpio_init(TRIG_PIN1);
    gpio_set_dir(TRIG_PIN1, GPIO_OUT);
    gpio_init(ECHO_PIN1);
    gpio_set_dir(ECHO_PIN1, GPIO_IN);

    gpio_init(TRIG_PIN2);
    gpio_set_dir(TRIG_PIN2, GPIO_OUT);
    gpio_init(ECHO_PIN2);
    gpio_set_dir(ECHO_PIN2, GPIO_IN);

    while (1) {
        // One sensor at a time so their pings don't interfere with each other
        update_spot(TRIG_PIN1, ECHO_PIN1, &spot1_occupancy);
        vTaskDelay(pdMS_TO_TICKS(50));
        update_spot(TRIG_PIN2, ECHO_PIN2, &spot2_occupancy);
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}

// ---------------------------------------------------------------------------
// HTTP server (lwIP raw TCP API)
//
// All callbacks below run inside the lwIP context, so they must stay short
// and keep stack usage small.
// ---------------------------------------------------------------------------
static const char HTML_PAGE[] =
    "<!DOCTYPE html><html><head><meta charset=\"utf-8\">"
    "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
    "<title>Parking Spots</title>"
    "<style>body{font-family:sans-serif;text-align:center;margin-top:10vh}"
    ".g{display:flex;justify-content:center;gap:2rem;flex-wrap:wrap}"
    ".c{min-width:10rem}.v{font-size:2.5rem}</style></head><body>"
    "<h1>Parking</h1><div class=\"g\">"
    "<div class=\"c\"><h2>Spot 1</h2><div class=\"v\" id=\"s1\">--</div></div>"
    "<div class=\"c\"><h2>Spot 2</h2><div class=\"v\" id=\"s2\">--</div></div>"
    "</div><script>"
    "function set(id,o){const e=document.getElementById(id);"
    "if(o===undefined){e.textContent='offline';e.style.color='';return;}"
    "e.textContent=o?'Occupied':'Free';e.style.color=o?'#c00':'#0a0';}"
    "async function u(){try{const r=await fetch('/api/occupancy');"
    "const j=await r.json();set('s1',j.spot1_occupied);set('s2',j.spot2_occupied);"
    "}catch(x){set('s1');set('s2');}}"
    "u();setInterval(u,500);"
    "</script></body></html>";

static err_t http_close(struct tcp_pcb *pcb) {
    tcp_arg(pcb, NULL);
    tcp_recv(pcb, NULL);
    tcp_poll(pcb, NULL, 0);
    tcp_err(pcb, NULL);
    err_t e = tcp_close(pcb);
    if (e != ERR_OK) {
        tcp_abort(pcb);
        return ERR_ABRT;
    }
    return ERR_OK;
}

static err_t send_response(struct tcp_pcb *pcb, const char *status, const char *content_type,
                           const char *body, size_t body_len, u8_t body_flags) {
    char header[160];
    int hlen = snprintf(header, sizeof header,
                        "HTTP/1.1 %s\r\n"
                        "Content-Type: %s\r\n"
                        "Content-Length: %u\r\n"
                        "Cache-Control: no-store\r\n"
                        "Connection: close\r\n\r\n",
                        status, content_type, (unsigned)body_len);

    if (tcp_sndbuf(pcb) < (size_t)hlen + body_len) {
        return ERR_MEM;
    }
    err_t err = tcp_write(pcb, header, (u16_t)hlen, TCP_WRITE_FLAG_COPY | TCP_WRITE_FLAG_MORE);
    if (err == ERR_OK) {
        err = tcp_write(pcb, body, (u16_t)body_len, body_flags);
    }
    if (err == ERR_OK) {
        err = tcp_output(pcb);
    }
    return err;
}

static err_t http_recv(void *arg, struct tcp_pcb *pcb, struct pbuf *p, err_t err) {
    LWIP_UNUSED_ARG(arg);

    if (p == NULL) {            // remote side closed the connection
        return http_close(pcb);
    }
    if (err != ERR_OK) {
        pbuf_free(p);
        return err;
    }

    // Only the request line is needed ("GET /path HTTP/1.1")
    char line[40];
    u16_t n = pbuf_copy_partial(p, line, sizeof line - 1, 0);
    line[n] = '\0';
    tcp_recved(pcb, p->tot_len);
    pbuf_free(p);

    if (strncmp(line, "GET /api/occupancy", 18) == 0) {
        char json[64];
        int len = snprintf(json, sizeof json,
                           "{\"spot1_occupied\":%d,\"spot2_occupied\":%d}",
                           spot1_occupancy, spot2_occupancy);
        send_response(pcb, "200 OK", "application/json", json, (size_t)len, TCP_WRITE_FLAG_COPY);
    } else if (strncmp(line, "GET / ", 6) == 0 || strncmp(line, "GET /?", 6) == 0) {
        // Static page lives in flash, so no copy is needed
        send_response(pcb, "200 OK", "text/html", HTML_PAGE, sizeof HTML_PAGE - 1, 0);
    } else {
        static const char nf[] = "Not found";
        send_response(pcb, "404 Not Found", "text/plain", nf, sizeof nf - 1, 0);
    }

    // lwIP keeps the queued data and sends it before the FIN
    return http_close(pcb);
}

static err_t http_poll(void *arg, struct tcp_pcb *pcb) {
    LWIP_UNUSED_ARG(arg);
    return http_close(pcb);     // close idle connections (~5 s)
}

static err_t http_accept(void *arg, struct tcp_pcb *client, err_t err) {
    LWIP_UNUSED_ARG(arg);
    if (err != ERR_OK || client == NULL) {
        return ERR_VAL;
    }
    tcp_recv(client, http_recv);
    printf("data sent through internet. spot1 is %d, spot2 is %d\n",
           spot1_occupancy, spot2_occupancy);
    tcp_poll(client, http_poll, 10);    // 10 * 500 ms
    return ERR_OK;
}

static bool http_server_start(void) {
    bool ok = false;

    cyw43_arch_lwip_begin();
    struct tcp_pcb *pcb = tcp_new_ip_type(IPADDR_TYPE_ANY);
    if (pcb) {
        if (tcp_bind(pcb, IP_ANY_TYPE, HTTP_PORT) == ERR_OK) {
            struct tcp_pcb *listen_pcb = tcp_listen_with_backlog(pcb, 4);
            if (listen_pcb) {       // the original pcb is freed on success
                tcp_accept(listen_pcb, http_accept);
                pcb = NULL;
                ok = true;
            }
        }
        if (pcb) {
            tcp_close(pcb);
        }
    }
    cyw43_arch_lwip_end();

    return ok;
}

static void http_server_task(void *params) {
    if (cyw43_arch_init()) {
        printf("cyw43 init failed\n");
        vTaskDelete(NULL);
    }
    cyw43_arch_enable_sta_mode();

    bool server_started = false;

    while (true) {
        // (Re)connect whenever the link is down
        if (cyw43_wifi_link_status(&cyw43_state, CYW43_ITF_STA) != CYW43_LINK_UP) {
            cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 0);
            printf("Connecting to Wi-Fi \"%s\"...\n", WIFI_SSID);

            if (cyw43_arch_wifi_connect_timeout_ms(WIFI_SSID, WIFI_PASSWORD,
                                                   CYW43_AUTH_WPA2_MIXED_PSK, 30000)) {
                printf("Wi-Fi connect failed, retrying...\n");
                vTaskDelay(pdMS_TO_TICKS(2000));
                continue;
            }

            cyw43_arch_lwip_begin();
            printf("Connected. Open http://%s/\n", ip4addr_ntoa(netif_ip4_addr(netif_default)));
            cyw43_arch_lwip_end();
            cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, 1);   // LED on = online
        }

        if (!server_started) {
            server_started = http_server_start();
            printf(server_started ? "HTTP server listening on port %d\n"
                                  : "HTTP server failed to start (port %d)\n", HTTP_PORT);
        }

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

// ---------------------------------------------------------------------------
int main(void) {
    stdio_init_all();
    TaskHandle_t httpHandle, distanceHandle;
    xTaskCreate(http_server_task, "http", 1024, NULL, 1, &httpHandle);
    xTaskCreate(ultrasonic_task, "distance", 512, NULL, 1, &distanceHandle);
    vTaskCoreAffinitySet(httpHandle, 1 << 0);       // core 0 only
    vTaskCoreAffinitySet(distanceHandle, 1 << 1);   // core 1 only
    vTaskStartScheduler();
    while (true) {}
}