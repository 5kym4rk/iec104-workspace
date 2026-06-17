#ifndef GATEWAY_CONFIG_H
#define GATEWAY_CONFIG_H

#ifndef MAX_SERVERS
#define MAX_SERVERS 4
#endif

/*
 * Mỗi server IEC104 độc lập phục vụ một Master. Hai server phân biệt nhau
 * bằng cặp (ip, port): cùng IP thì khác port, hoặc cùng port thì khác IP
 * (bind trên 2 card mạng / 2 cổng Ethernet khác nhau).
 */
typedef struct {
    int used;
    char name[32];        /* nhãn để in log, ví dụ "Master1" */
    char ip[64];          /* IP server bind (0.0.0.0 = mọi card mạng) */
    char remote_ip[64];   /* IP Master được phép kết nối (0.0.0.0 = chấp nhận mọi IP) */
    int port;
    int common_address;
} ServerConfig;

typedef struct {
    ServerConfig servers[MAX_SERVERS];
    int server_count;

    /* Tham số IEC104 dùng chung cho mọi server. */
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
