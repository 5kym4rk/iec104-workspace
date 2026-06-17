#ifndef IEC104_GATEWAY_H
#define IEC104_GATEWAY_H

#include "gateway_config.h"
#include "ioa_mapping.h"

int iec104_gateway_start(const GatewayConfig *cfg);
void iec104_gateway_stop(void);

/* MQTT -> IEC104: đẩy giá trị lên TẤT CẢ server có ánh xạ IOA cho mapping này. */
void iec104_gateway_on_mqtt_value(const IoaMapping *map, const char *payload);

/* IEC104 -> MQTT: lệnh đến từ server_index với IOA tương ứng. */
void iec104_gateway_on_command(int server_index, int type_id, int ioa, float value);

void iec104_send_all_current_values(void);

#endif
