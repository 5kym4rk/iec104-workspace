#ifndef IEC104_FREYR_ADAPTER_H
#define IEC104_FREYR_ADAPTER_H

typedef void (*iec104_command_callback_t)(int type_id, int ioa, float value);

void freyr_set_command_callback(iec104_command_callback_t cb);

int freyr_iec104_start_server(const char *ip,
                              int port,
                              int common_address,
                              int t0,
                              int t1,
                              int t2,
                              int t3,
                              int window_w,
                              int window_k,
                              int event_buffer_size,
                              int cot_size,
                              int asdu_size,
                              int ioa_size);

int freyr_iec104_stop_server(void);

int freyr_update_single_point(int common_address, int ioa, int type_id, int value, int gen_event);
int freyr_update_double_point(int common_address, int ioa, int type_id, int value, int gen_event);
int freyr_update_float_point(int common_address, int ioa, int type_id, float value, int gen_event);

#endif
