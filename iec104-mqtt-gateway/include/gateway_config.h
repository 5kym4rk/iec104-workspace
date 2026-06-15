#ifndef GATEWAY_CONFIG_H
#define GATEWAY_CONFIG_H

typedef struct {
    char iec_ip[64];
    int iec_port;
    int common_address;
    int t0;
    int t1;
    int t2;
    int t3;
    int window_w;
    int window_k;
    int event_buffer_size;
    int cot_size;   /* Cause of Transmission size: 1 hoặc 2 byte (mặc định 2) */
    int asdu_size;  /* Common/ASDU address size (byte). SDK cố định = 2, chỉ để validate */
    int ioa_size;   /* IOA size (byte). SDK cố định = 3, chỉ để validate */

    char mqtt_host[128];
    int mqtt_port;
    char mqtt_client_id[128];
    char mqtt_subscribe_topic[256];
} GatewayConfig;

void gateway_config_set_defaults(GatewayConfig *cfg);
int gateway_config_load(const char *path, GatewayConfig *cfg);
void gateway_config_print(const GatewayConfig *cfg);

#endif
