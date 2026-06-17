#include "gateway_config.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

static void trim(char *s) {
    char *p = s;
    while (isspace((unsigned char)*p)) p++;
    if (p != s) memmove(s, p, strlen(p) + 1);

    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) {
        s[n - 1] = '\0';
        n--;
    }
}

void gateway_config_set_defaults(GatewayConfig *cfg) {
    memset(cfg, 0, sizeof(*cfg));

    /* Mặc định: 2 server cho 2 Master, cùng IP nhưng khác port. */
    cfg->server_count = 2;

    cfg->servers[0].used = 1;
    strcpy(cfg->servers[0].name, "Master1");
    strcpy(cfg->servers[0].ip, "0.0.0.0");
    strcpy(cfg->servers[0].remote_ip, "0.0.0.0");
    cfg->servers[0].port = 2404;
    cfg->servers[0].common_address = 1;

    cfg->servers[1].used = 1;
    strcpy(cfg->servers[1].name, "Master2");
    strcpy(cfg->servers[1].ip, "0.0.0.0");
    strcpy(cfg->servers[1].remote_ip, "0.0.0.0");
    cfg->servers[1].port = 2405;
    cfg->servers[1].common_address = 1;

    cfg->t0 = 30;
    cfg->t1 = 15;
    cfg->t2 = 10;
    cfg->t3 = 20;
    cfg->window_w = 8;
    cfg->window_k = 12;
    cfg->event_buffer_size = 50;
    cfg->cot_size = 2;
    cfg->asdu_size = 2;
    cfg->ioa_size = 3;

    strcpy(cfg->mqtt_host, "localhost");
    cfg->mqtt_port = 1883;
    strcpy(cfg->mqtt_client_id, "iec104-mqtt-gateway");
    strcpy(cfg->mqtt_subscribe_topic, "edge/edge0/channel/#");
}

/* Trả về index nếu section là "serverN" (N = 0..MAX_SERVERS-1), ngược lại -1. */
static int parse_server_section(const char *section) {
    if (strncmp(section, "server", 6) != 0) return -1;
    const char *num = section + 6;
    if (*num == '\0' || !isdigit((unsigned char)*num)) return -1;
    int idx = atoi(num);
    if (idx < 0 || idx >= MAX_SERVERS) return -1;
    return idx;
}

int gateway_config_load(const char *path, GatewayConfig *cfg) {
    gateway_config_set_defaults(cfg);

    FILE *f = fopen(path, "r");
    if (!f) {
        printf("[CONFIG] Cannot open %s, using defaults\n", path);
        return -1;
    }

    /*
     * Nếu file có ít nhất một section [serverN], ta coi như người dùng tự
     * khai báo danh sách server và loại bỏ mặc định để tránh trộn lẫn.
     */
    int saw_server_section = 0;

    char line[512];
    char section[64] = "";

    while (fgets(line, sizeof(line), f)) {
        trim(line);

        if (line[0] == '\0' || line[0] == '#' || line[0] == ';') continue;

        if (line[0] == '[') {
            char *end = strchr(line, ']');
            if (end) {
                *end = '\0';
                snprintf(section, sizeof(section), "%.*s",
                         (int)(sizeof(section) - 1), line + 1);

                int idx = parse_server_section(section);
                if (idx >= 0 && !saw_server_section) {
                    /* Lần đầu thấy [serverN] -> xóa mặc định. */
                    saw_server_section = 1;
                    for (int s = 0; s < MAX_SERVERS; s++) cfg->servers[s].used = 0;
                    cfg->server_count = 0;
                }
                if (idx >= 0) {
                    cfg->servers[idx].used = 1;
                    if (idx + 1 > cfg->server_count) cfg->server_count = idx + 1;
                    if (cfg->servers[idx].name[0] == '\0')
                        snprintf(cfg->servers[idx].name, sizeof(cfg->servers[idx].name),
                                 "Master%d", idx + 1);
                    /* IP/port mặc định nếu user không khai. */
                    if (cfg->servers[idx].ip[0] == '\0')
                        strcpy(cfg->servers[idx].ip, "0.0.0.0");
                    if (cfg->servers[idx].remote_ip[0] == '\0')
                        strcpy(cfg->servers[idx].remote_ip, "0.0.0.0");
                    if (cfg->servers[idx].port == 0)
                        cfg->servers[idx].port = 2404 + idx;
                    if (cfg->servers[idx].common_address == 0)
                        cfg->servers[idx].common_address = 1;
                }
            }
            continue;
        }

        char *eq = strchr(line, '=');
        if (!eq) continue;

        *eq = '\0';
        char *key = line;
        char *value = eq + 1;

        trim(key);
        trim(value);

        int sidx = parse_server_section(section);
        if (sidx >= 0) {
            ServerConfig *sc = &cfg->servers[sidx];
            if (strcmp(key, "name") == 0) snprintf(sc->name, sizeof(sc->name), "%s", value);
            else if (strcmp(key, "ip") == 0) snprintf(sc->ip, sizeof(sc->ip), "%s", value);
            else if (strcmp(key, "remote_ip") == 0) snprintf(sc->remote_ip, sizeof(sc->remote_ip), "%s", value);
            else if (strcmp(key, "port") == 0) sc->port = atoi(value);
            else if (strcmp(key, "common_address") == 0) sc->common_address = atoi(value);
        } else if (strcmp(section, "iec104") == 0) {
            /* Khóa server_ip/server_port/common_address (legacy) -> server0. */
            if (strcmp(key, "server_ip") == 0) snprintf(cfg->servers[0].ip, sizeof(cfg->servers[0].ip), "%s", value);
            else if (strcmp(key, "server_port") == 0) cfg->servers[0].port = atoi(value);
            else if (strcmp(key, "common_address") == 0) cfg->servers[0].common_address = atoi(value);
            else if (strcmp(key, "t0") == 0) cfg->t0 = atoi(value);
            else if (strcmp(key, "t1") == 0) cfg->t1 = atoi(value);
            else if (strcmp(key, "t2") == 0) cfg->t2 = atoi(value);
            else if (strcmp(key, "t3") == 0) cfg->t3 = atoi(value);
            else if (strcmp(key, "window_w") == 0) cfg->window_w = atoi(value);
            else if (strcmp(key, "window_k") == 0) cfg->window_k = atoi(value);
            else if (strcmp(key, "event_buffer_size") == 0) cfg->event_buffer_size = atoi(value);
            else if (strcmp(key, "cot_size") == 0) cfg->cot_size = atoi(value);
            else if (strcmp(key, "asdu_size") == 0) cfg->asdu_size = atoi(value);
            else if (strcmp(key, "ioa_size") == 0) cfg->ioa_size = atoi(value);
        } else if (strcmp(section, "mqtt") == 0) {
            if (strcmp(key, "host") == 0) snprintf(cfg->mqtt_host, sizeof(cfg->mqtt_host), "%s", value);
            else if (strcmp(key, "port") == 0) cfg->mqtt_port = atoi(value);
            else if (strcmp(key, "client_id") == 0) snprintf(cfg->mqtt_client_id, sizeof(cfg->mqtt_client_id), "%s", value);
            else if (strcmp(key, "subscribe_topic") == 0) snprintf(cfg->mqtt_subscribe_topic, sizeof(cfg->mqtt_subscribe_topic), "%s", value);
        }
    }

    fclose(f);
    return 0;
}

void gateway_config_print(const GatewayConfig *cfg) {
    printf("[CONFIG] %d IEC104 server(s):\n", cfg->server_count);
    for (int s = 0; s < cfg->server_count; s++) {
        if (!cfg->servers[s].used) continue;
        printf("[CONFIG]   server%d %s -> bind %s:%d CA=%d allow_master=%s\n",
               s, cfg->servers[s].name, cfg->servers[s].ip,
               cfg->servers[s].port, cfg->servers[s].common_address,
               cfg->servers[s].remote_ip);
    }
    printf("[CONFIG] t0=%d t1=%d t2=%d t3=%d w=%d k=%d\n",
           cfg->t0, cfg->t1, cfg->t2, cfg->t3, cfg->window_w, cfg->window_k);
    printf("[CONFIG] cot_size=%d asdu_size=%d ioa_size=%d\n",
           cfg->cot_size, cfg->asdu_size, cfg->ioa_size);
    printf("[CONFIG] MQTT broker: %s:%d\n", cfg->mqtt_host, cfg->mqtt_port);
    printf("[CONFIG] MQTT subscribe: %s\n", cfg->mqtt_subscribe_topic);
}
