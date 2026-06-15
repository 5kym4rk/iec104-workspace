#include "iec104_gateway.h"

#include "gateway_state.h"
#include "mqtt_bridge.h"
#include "iec104_freyr_adapter.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_common_address = 1;

int iec104_gateway_start(const GatewayConfig *cfg) {
    g_common_address = cfg->common_address;

    freyr_set_command_callback(iec104_gateway_on_command);

    return freyr_iec104_start_server(
        cfg->iec_ip,
        cfg->iec_port,
        cfg->common_address,
        cfg->t0,
        cfg->t1,
        cfg->t2,
        cfg->t3,
        cfg->window_w,
        cfg->window_k,
        cfg->event_buffer_size,
        cfg->cot_size,
        cfg->asdu_size,
        cfg->ioa_size
    );
}

void iec104_gateway_stop(void) {
    freyr_iec104_stop_server();
}

void iec104_gateway_on_mqtt_value(const IoaMapping *map, const char *payload) {
    if (!map || !payload) return;

    /* OpenEMS phát "null" khi channel chưa có giá trị. Bỏ qua, không gửi
     * update để tránh hiểu nhầm thành giá trị 0 hợp lệ. */
    if (payload[0] == '\0' || strcmp(payload, "null") == 0) {
        printf("[IEC104-GW] Skip null payload IOA=%d\n", map->ioa);
        return;
    }

    switch (map->type_id) {
        case IEC_TYPE_M_SP_NA_1:
        case IEC_TYPE_M_SP_TB_1: {
            int value = atoi(payload) ? 1 : 0;
            iec104_send_single_point(map->ioa, map->type_id, value);
            break;
        }

        case IEC_TYPE_M_DP_NA_1:
        case IEC_TYPE_M_DP_TB_1: {
            int value = atoi(payload);
            iec104_send_double_point(map->ioa, map->type_id, value);
            break;
        }

        case IEC_TYPE_M_ME_NC_1:
        case IEC_TYPE_M_ME_TF_1: {
            float value = (float)atof(payload);
            iec104_send_float_point(map->ioa, map->type_id, value);
            break;
        }

        default:
            printf("[IEC104-GW] Unsupported monitor type=%d IOA=%d\n",
                   map->type_id, map->ioa);
            break;
    }
}

void iec104_gateway_on_command(int type_id, int ioa, float value) {
    char payload[128];

    printf("[IEC104-GW] Command type=%d IOA=%d value=%f\n", type_id, ioa, value);

    switch (type_id) {
        case IEC_TYPE_C_SC_NA_1:
            snprintf(payload, sizeof(payload), "%d", value != 0.0f ? 1 : 0);
            mqtt_publish_command_by_ioa(ioa, payload);
            break;

        case IEC_TYPE_C_DC_NA_1:
            snprintf(payload, sizeof(payload), "%d", (int)value);
            mqtt_publish_command_by_ioa(ioa, payload);
            break;

        case IEC_TYPE_C_SE_NA_1:
        case IEC_TYPE_C_SE_NC_1:
            snprintf(payload, sizeof(payload), "%.6f", value);
            mqtt_publish_command_by_ioa(ioa, payload);
            break;

        default:
            printf("[IEC104-GW] Unsupported command type=%d IOA=%d\n", type_id, ioa);
            break;
    }
}

void iec104_send_single_point(int ioa, int type_id, int value) {
    state_set_bool(ioa, value);
    freyr_update_single_point(g_common_address, ioa, type_id, value, 1);
}

void iec104_send_double_point(int ioa, int type_id, int value) {
    state_set_double(ioa, value);
    freyr_update_double_point(g_common_address, ioa, type_id, value, 1);
}

void iec104_send_float_point(int ioa, int type_id, float value) {
    state_set_float(ioa, value);
    freyr_update_float_point(g_common_address, ioa, type_id, value, 1);
}

void iec104_send_all_current_values(void) {
    const IoaMapping *maps = ioa_mapping_get_all();
    int count = ioa_mapping_count();

    for (int i = 0; i < count; i++) {
        if (!maps[i].used || maps[i].direction != MAP_DIR_MONITOR) continue;

        int ivalue = 0;
        float fvalue = 0.0f;

        switch (maps[i].type_id) {
            case IEC_TYPE_M_SP_NA_1:
            case IEC_TYPE_M_SP_TB_1:
                if (state_get_bool(maps[i].ioa, &ivalue)) {
                    freyr_update_single_point(g_common_address, maps[i].ioa, maps[i].type_id, ivalue, 0);
                }
                break;

            case IEC_TYPE_M_DP_NA_1:
            case IEC_TYPE_M_DP_TB_1:
                if (state_get_double(maps[i].ioa, &ivalue)) {
                    freyr_update_double_point(g_common_address, maps[i].ioa, maps[i].type_id, ivalue, 0);
                }
                break;

            case IEC_TYPE_M_ME_NC_1:
            case IEC_TYPE_M_ME_TF_1:
                if (state_get_float(maps[i].ioa, &fvalue)) {
                    freyr_update_float_point(g_common_address, maps[i].ioa, maps[i].type_id, fvalue, 0);
                }
                break;

            default:
                break;
        }
    }

    printf("[IEC104-GW] Current values refreshed\n");
}
