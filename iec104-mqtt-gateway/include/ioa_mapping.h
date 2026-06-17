#ifndef IOA_MAPPING_H
#define IOA_MAPPING_H

#define MAX_IOA_MAPPINGS 512

#ifndef MAX_SERVERS
#define MAX_SERVERS 4
#endif

typedef enum {
    MAP_DIR_UNKNOWN = 0,
    MAP_DIR_MONITOR = 1,
    MAP_DIR_COMMAND = 2
} MappingDirection;

typedef enum {
    IEC_TYPE_UNKNOWN = 0,
    IEC_TYPE_M_SP_NA_1 = 1,
    IEC_TYPE_M_DP_NA_1 = 3,
    IEC_TYPE_M_ME_NC_1 = 13,
    IEC_TYPE_M_SP_TB_1 = 30,
    IEC_TYPE_M_DP_TB_1 = 31,
    IEC_TYPE_M_ME_TF_1 = 36,
    IEC_TYPE_C_SC_NA_1 = 45,
    IEC_TYPE_C_DC_NA_1 = 46,
    IEC_TYPE_C_SE_NA_1 = 48,
    IEC_TYPE_C_SE_NC_1 = 50
} IecTypeId;

/*
 * Mỗi nguồn dữ liệu (source_key) ánh xạ tới một IOA RIÊNG cho từng server.
 * ioa[s] = -1 nghĩa là nguồn này không được phục vụ trên server thứ s.
 * Nhờ vậy cùng một giá trị từ MQTT có thể đẩy lên Master1 với IOA khác
 * Master2 (ví dụ register 5 -> IOA 1000 cho server0, IOA 2000 cho server1).
 */
typedef struct {
    int used;
    char source_key[64];
    IecTypeId type_id;
    MappingDirection direction;
    char mqtt_topic[256];
    int ioa[MAX_SERVERS];
    char description[256];
} IoaMapping;

/* server_count: số cột IOA đọc từ CSV (sau cột mqtt_topic). */
int ioa_mapping_load(const char *path, int server_count);
int ioa_mapping_count(void);
const IoaMapping *ioa_mapping_get_all(void);

const IoaMapping *ioa_mapping_find_by_topic(const char *topic);

/* Tra ngược lệnh từ một server cụ thể: (server_index, ioa) -> mapping. */
const IoaMapping *ioa_mapping_find_by_server_ioa(int server_index,
                                                 int ioa,
                                                 MappingDirection direction);

const char *ioa_type_to_string(IecTypeId type_id);
IecTypeId ioa_type_from_string(const char *s);

#endif
