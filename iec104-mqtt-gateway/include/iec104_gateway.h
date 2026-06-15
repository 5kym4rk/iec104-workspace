#ifndef IEC104_GATEWAY_H
#define IEC104_GATEWAY_H

#include "gateway_config.h"
#include "ioa_mapping.h"

int iec104_gateway_start(const GatewayConfig *cfg);
void iec104_gateway_stop(void);

void iec104_gateway_on_mqtt_value(const IoaMapping *map, const char *payload);
void iec104_gateway_on_command(int type_id, int ioa, float value);

void iec104_send_single_point(int ioa, int type_id, int value);
void iec104_send_double_point(int ioa, int type_id, int value);
void iec104_send_float_point(int ioa, int type_id, float value);

void iec104_send_all_current_values(void);

#endif
