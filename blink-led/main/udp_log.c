#include "udp_log.h"
#include "esp_log.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>

static const char *TAG = "udp_log";

/* UDP socket handle and destination address. */
static int s_udp_sock = -1;
static struct sockaddr_in s_dest_addr;
static int s_ready = 0;

esp_err_t udp_log_init(const char *workbench_ip)
{
    /* Create UDP socket (IPv4). */
    s_udp_sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s_udp_sock < 0) {
        ESP_LOGE(TAG, "Failed to create UDP socket");
        return ESP_FAIL;
    }

    /* Set destination address. */
    memset(&s_dest_addr, 0, sizeof(s_dest_addr));
    s_dest_addr.sin_family = AF_INET;
    s_dest_addr.sin_port = htons(UDP_LOG_WORKBENCH_PORT);
    if (inet_aton(workbench_ip, &s_dest_addr.sin_addr) == 0) {
        ESP_LOGE(TAG, "Invalid workbench IP: %s", workbench_ip);
        close(s_udp_sock);
        s_udp_sock = -1;
        return ESP_ERR_INVALID_ARG;
    }

    /* Set socket to non-blocking so UDP sends don't block the task. */
    struct timeval tv = { 0, 200000 }; /* 200ms timeout */
    setsockopt(s_udp_sock, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));

    s_ready = 1;
    ESP_LOGI(TAG, "UDP logging initialized to %s:%d", workbench_ip, UDP_LOG_WORKBENCH_PORT);
    return ESP_OK;
}

void udp_log_send(const char *tag, const char *msg)
{
    if (!s_ready || s_udp_sock < 0) return;

    /* Format: "[<tag>] <msg>\n" — matches workbench log parser format. */
    char line[UDP_LOG_MAX_LINE_LEN];
    int len = snprintf(line, sizeof(line), "[%s] %s\n", tag, msg);

    if (len > 0 && (size_t)len < sizeof(line)) {
        /* Send to UDP destination. Silently discard on error — WiFi may be down. */
        sendto(s_udp_sock, line, len, 0,
               (struct sockaddr *)&s_dest_addr, sizeof(s_dest_addr));
    }
}

int udp_log_is_ready(void)
{
    return s_ready && s_udp_sock >= 0;
}
