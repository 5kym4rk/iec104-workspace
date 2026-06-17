#ifndef IEC104_FREYR_ADAPTER_H
#define IEC104_FREYR_ADAPTER_H

/* Lệnh nhận được kèm theo server_index để biết Master nào gửi. */
typedef void (*iec104_command_callback_t)(int server_index, int type_id, int ioa, float value);

void freyr_set_command_callback(iec104_command_callback_t cb);

/*
 * Khởi động một server IEC104 độc lập ở vị trí server_index (0..MAX-1).
 * Danh sách object được sinh từ ioa_mapping ứng với server_index (cột IOA
 * riêng của server đó). Gọi nhiều lần với index khác nhau để chạy nhiều
 * server song song trong cùng một tiến trình.
 */
int freyr_iec104_start_server(int server_index,
                              const char *ip,
                              const char *remote_ip,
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

int freyr_iec104_stop_server(int server_index);
void freyr_iec104_stop_all(void);

int freyr_update_single_point(int server_index, int common_address, int ioa, int type_id, int value, int gen_event);
int freyr_update_double_point(int server_index, int common_address, int ioa, int type_id, int value, int gen_event);
int freyr_update_float_point(int server_index, int common_address, int ioa, int type_id, float value, int gen_event);

#endif
