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

    strcpy(cfg->iec_ip, "0.0.0.0");
    cfg->iec_port = 2404;
    cfg->common_address = 1;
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

int gateway_config_load(const char *path, GatewayConfig *cfg) {
    gateway_config_set_defaults(cfg);

    FILE *f = fopen(path, "r");
    if (!f) {
        printf("[CONFIG] Cannot open %s, using defaults\n", path);
        return -1;
    }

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

        if (strcmp(section, "iec104") == 0) {
            if (strcmp(key, "server_ip") == 0) snprintf(cfg->iec_ip, sizeof(cfg->iec_ip), "%s", value);
            else if (strcmp(key, "server_port") == 0) cfg->iec_port = atoi(value);
            else if (strcmp(key, "common_address") == 0) cfg->common_address = atoi(value);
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
    printf("[CONFIG] IEC104 server: %s:%d\n", cfg->iec_ip, cfg->iec_port);
    printf("[CONFIG] CA=%d t0=%d t1=%d t2=%d t3=%d w=%d k=%d\n",
           cfg->common_address, cfg->t0, cfg->t1, cfg->t2, cfg->t3,
           cfg->window_w, cfg->window_k);
    printf("[CONFIG] cot_size=%d asdu_size=%d ioa_size=%d\n",
           cfg->cot_size, cfg->asdu_size, cfg->ioa_size);
    printf("[CONFIG] MQTT broker: %s:%d\n", cfg->mqtt_host, cfg->mqtt_port);
    printf("[CONFIG] MQTT subscribe: %s\n", cfg->mqtt_subscribe_topic);
}
