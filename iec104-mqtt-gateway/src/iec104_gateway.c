#include "iec104_gateway.h"

#include "gateway_state.h"
#include "mqtt_bridge.h"
#include "iec104_freyr_adapter.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Giữ bản sao cấu hình để biết số server và common_address của từng server. */
static GatewayConfig g_cfg;

int iec104_gateway_start(const GatewayConfig *cfg) {
    g_cfg = *cfg;

    freyr_set_command_callback(iec104_gateway_on_command);

    int started = 0;
    for (int s = 0; s < g_cfg.server_count; s++) {
        if (!g_cfg.servers[s].used) continue;

        int rc = freyr_iec104_start_server(
            s,
            g_cfg.servers[s].ip,
            g_cfg.servers[s].remote_ip,
            g_cfg.servers[s].port,
            g_cfg.servers[s].common_address,
            g_cfg.t0,
            g_cfg.t1,
            g_cfg.t2,
            g_cfg.t3,
            g_cfg.window_w,
            g_cfg.window_k,
            g_cfg.event_buffer_size,
            g_cfg.cot_size,
            g_cfg.asdu_size,
            g_cfg.ioa_size
        );

        if (rc != 0) {
            printf("[IEC104-GW] Server %d (%s) failed to start\n", s, g_cfg.servers[s].name);
            freyr_iec104_stop_all();
            return -1;
        }
        started++;
    }

    if (started == 0) {
        printf("[IEC104-GW] No server configured\n");
        return -1;
    }

    printf("[IEC104-GW] %d server(s) started\n", started);
    return 0;
}

void iec104_gateway_stop(void) {
    freyr_iec104_stop_all();
}

/* Đẩy một giá trị đã giải mã lên mọi server có IOA cho mapping này. */
static void push_to_all_servers(const IoaMapping *map, int ivalue, float fvalue, int is_float) {
    for (int s = 0; s < g_cfg.server_count; s++) {
        int ioa = map->ioa[s];
        if (ioa < 0) continue;

        int ca = g_cfg.servers[s].common_address;

        switch (map->type_id) {
            case IEC_TYPE_M_SP_NA_1:
            case IEC_TYPE_M_SP_TB_1:
                state_set_bool(ioa, ivalue);
                freyr_update_single_point(s, ca, ioa, map->type_id, ivalue, 1);
                break;

            case IEC_TYPE_M_DP_NA_1:
            case IEC_TYPE_M_DP_TB_1:
                state_set_double(ioa, ivalue);
                freyr_update_double_point(s, ca, ioa, map->type_id, ivalue, 1);
                break;

            case IEC_TYPE_M_ME_NC_1:
            case IEC_TYPE_M_ME_TF_1:
                state_set_float(ioa, fvalue);
                freyr_update_float_point(s, ca, ioa, map->type_id, fvalue, 1);
                break;

            default:
                printf("[IEC104-GW] Unsupported monitor type=%d source=%s\n",
                       map->type_id, map->source_key);
                return;
        }

        (void)is_float;
    }
}

void iec104_gateway_on_mqtt_value(const IoaMapping *map, const char *payload) {
    if (!map || !payload) return;

    /* OpenEMS phát "null" khi channel chưa có giá trị. Bỏ qua, không gửi
     * update để tránh hiểu nhầm thành giá trị 0 hợp lệ. */
    if (payload[0] == '\0' || strcmp(payload, "null") == 0) {
        printf("[IEC104-GW] Skip null payload source=%s\n", map->source_key);
        return;
    }

    switch (map->type_id) {
        case IEC_TYPE_M_SP_NA_1:
        case IEC_TYPE_M_SP_TB_1: {
            int value = atoi(payload) ? 1 : 0;
            push_to_all_servers(map, value, 0.0f, 0);
            break;
        }

        case IEC_TYPE_M_DP_NA_1:
        case IEC_TYPE_M_DP_TB_1: {
            int value = atoi(payload);
            push_to_all_servers(map, value, 0.0f, 0);
            break;
        }

        case IEC_TYPE_M_ME_NC_1:
        case IEC_TYPE_M_ME_TF_1: {
            float value = (float)atof(payload);
            push_to_all_servers(map, 0, value, 1);
            break;
        }

        default:
            printf("[IEC104-GW] Unsupported monitor type=%d source=%s\n",
                   map->type_id, map->source_key);
            break;
    }
}

void iec104_gateway_on_command(int server_index, int type_id, int ioa, float value) {
    char payload[128];

    printf("[IEC104-GW] Command server=%d type=%d IOA=%d value=%f\n",
           server_index, type_id, ioa, value);

    switch (type_id) {
        case IEC_TYPE_C_SC_NA_1:
            snprintf(payload, sizeof(payload), "%d", value != 0.0f ? 1 : 0);
            mqtt_publish_command(server_index, ioa, payload);
            break;

        case IEC_TYPE_C_DC_NA_1:
            snprintf(payload, sizeof(payload), "%d", (int)value);
            mqtt_publish_command(server_index, ioa, payload);
            break;

        case IEC_TYPE_C_SE_NA_1:
        case IEC_TYPE_C_SE_NC_1:
            snprintf(payload, sizeof(payload), "%.6f", value);
            mqtt_publish_command(server_index, ioa, payload);
            break;

        default:
            printf("[IEC104-GW] Unsupported command type=%d IOA=%d\n", type_id, ioa);
            break;
    }
}

void iec104_send_all_current_values(void) {
    const IoaMapping *maps = ioa_mapping_get_all();
    int count = ioa_mapping_count();

    for (int i = 0; i < count; i++) {
        if (!maps[i].used || maps[i].direction != MAP_DIR_MONITOR) continue;

        for (int s = 0; s < g_cfg.server_count; s++) {
            int ioa = maps[i].ioa[s];
            if (ioa < 0) continue;

            int ca = g_cfg.servers[s].common_address;
            int ivalue = 0;
            float fvalue = 0.0f;

            switch (maps[i].type_id) {
                case IEC_TYPE_M_SP_NA_1:
                case IEC_TYPE_M_SP_TB_1:
                    if (state_get_bool(ioa, &ivalue))
                        freyr_update_single_point(s, ca, ioa, maps[i].type_id, ivalue, 0);
                    break;

                case IEC_TYPE_M_DP_NA_1:
                case IEC_TYPE_M_DP_TB_1:
                    if (state_get_double(ioa, &ivalue))
                        freyr_update_double_point(s, ca, ioa, maps[i].type_id, ivalue, 0);
                    break;

                case IEC_TYPE_M_ME_NC_1:
                case IEC_TYPE_M_ME_TF_1:
                    if (state_get_float(ioa, &fvalue))
                        freyr_update_float_point(s, ca, ioa, maps[i].type_id, fvalue, 0);
                    break;

                default:
                    break;
            }
        }
    }

    printf("[IEC104-GW] Current values refreshed\n");
}
