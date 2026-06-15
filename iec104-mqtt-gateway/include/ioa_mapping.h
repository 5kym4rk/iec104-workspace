#ifndef IOA_MAPPING_H
#define IOA_MAPPING_H

#define MAX_IOA_MAPPINGS 512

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

typedef struct {
    int used;
    int ioa;
    IecTypeId type_id;
    MappingDirection direction;
    char mqtt_topic[256];
    char description[256];
} IoaMapping;

int ioa_mapping_load(const char *path);
int ioa_mapping_count(void);
const IoaMapping *ioa_mapping_get_all(void);

const IoaMapping *ioa_mapping_find_by_topic(const char *topic);
const IoaMapping *ioa_mapping_find_by_ioa(int ioa, MappingDirection direction);

const char *ioa_type_to_string(IecTypeId type_id);
IecTypeId ioa_type_from_string(const char *s);

#endif
