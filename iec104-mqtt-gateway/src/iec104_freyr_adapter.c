#include "iec104_freyr_adapter.h"

#include "ioa_mapping.h"
#include "iec104api.h"
#include "iec104types.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/*
 * File này là lớp bọc FreyrSCADA Linux SDK.
 * Các file gateway khác không gọi trực tiếp IEC104Create/IEC104Update.
 *
 * Hỗ trợ NHIỀU server IEC104 độc lập trong cùng một tiến trình: mỗi server
 * có một handle riêng trong g_server[]. u16ObjectId của mỗi server được đặt
 * bằng chính server_index, nhờ vậy callback lệnh biết Master nào vừa gửi.
 */

static IEC104Object g_server[MAX_SERVERS] = { NULL };
static iec104_command_callback_t g_command_cb = NULL;

static void fill_time(struct sIEC104DataAttributeData *data) {
    time_t now = time(NULL);
    struct tm *tmv = localtime(&now);
    if (!tmv) return;

    data->sTimeStamp.u8Day = (Unsigned8)tmv->tm_mday;
    data->sTimeStamp.u8Month = (Unsigned8)(tmv->tm_mon + 1);
    data->sTimeStamp.u16Year = (Unsigned16)(tmv->tm_year + 1900);
    data->sTimeStamp.u8Hour = (Unsigned8)tmv->tm_hour;
    data->sTimeStamp.u8Minute = (Unsigned8)tmv->tm_min;
    data->sTimeStamp.u8Seconds = (Unsigned8)tmv->tm_sec;
    data->sTimeStamp.u16MilliSeconds = 0;
    data->sTimeStamp.u16MicroSeconds = 0;
    data->sTimeStamp.i8DSTTime = 0;
    data->sTimeStamp.u8DayoftheWeek = (Unsigned8)tmv->tm_wday;
}

static int freyr_type_from_int(int type_id) {
    switch (type_id) {
        case 1: return M_SP_NA_1;
        case 3: return M_DP_NA_1;
        case 13: return M_ME_NC_1;
        case 30: return M_SP_TB_1;
        case 31: return M_DP_TB_1;
        case 36: return M_ME_TF_1;
        case 45: return C_SC_NA_1;
        case 46: return C_DC_NA_1;
        case 48: return C_SE_NA_1;
        case 50: return C_SE_NC_1;
        default: return type_id;
    }
}

static void add_object(struct sIEC104Object *obj,
                       const char *name,
                       int type_id,
                       int ioa,
                       int common_address,
                       int is_command) {
    memset(obj, 0, sizeof(*obj));

    snprintf((char *)obj->ai8Name, APP_OBJNAMESIZE, "%s", name);
    obj->eTypeID = freyr_type_from_int(type_id);
    obj->u32IOA = (Unsigned32)ioa;
    obj->u16Range = 1;
    obj->eIntroCOT = is_command ? NOTUSED : INRO1;
    obj->eControlModel = is_command ? DIRECT_OPERATE : STATUS_ONLY;
    obj->u32SBOTimeOut = 0;
    obj->u16CommonAddress = (Unsigned16)common_address;
}

void freyr_set_command_callback(iec104_command_callback_t cb) {
    g_command_cb = cb;
}

static float extract_command_value(struct sIEC104DataAttributeID *id,
                                   struct sIEC104DataAttributeData *value) {
    if (!id || !value || !value->pvData) return 0.0f;

    switch (id->eTypeID) {
        case C_SC_NA_1:
        case C_DC_NA_1: {
            Unsigned8 v = *((Unsigned8 *)value->pvData);
            return (float)v;
        }

        case C_SE_NA_1: {
            /* Giá trị chuẩn hóa truyền đi là Integer16, dải -32768..32767
             * tương ứng -1.0..+1.0. Quy đổi về dải vật lý chuẩn hóa. */
            Integer16 v = *((Integer16 *)value->pvData);
            return (float)v / 32768.0f;
        }

        case C_SE_NC_1: {
            Float32 v = *((Float32 *)value->pvData);
            return (float)v;
        }

        default:
            return 0.0f;
    }
}

static Integer16 cbOperate(Unsigned16 object_id,
                           struct sIEC104DataAttributeID *operate_id,
                           struct sIEC104DataAttributeData *operate_value,
                           struct sIEC104CommandParameters *operate_params,
                           tErrorValue *error_value) {
    (void)operate_params;
    (void)error_value;

    if (!operate_id || !operate_value) {
        return 0;
    }

    float v = extract_command_value(operate_id, operate_value);

    printf("[IEC104] OPERATE server=%u type=%d IOA=%lu CA=%u value=%f\n",
           object_id,
           operate_id->eTypeID,
           (unsigned long)operate_id->u32IOA,
           operate_id->u16CommonAddress,
           v);

    if (g_command_cb) {
        g_command_cb((int)object_id, (int)operate_id->eTypeID, (int)operate_id->u32IOA, v);
    }

    return 0;
}

static Integer16 cbSelect(Unsigned16 object_id,
                          struct sIEC104DataAttributeID *select_id,
                          struct sIEC104DataAttributeData *select_value,
                          struct sIEC104CommandParameters *select_params,
                          tErrorValue *error_value) {
    (void)object_id;
    (void)select_value;
    (void)select_params;
    (void)error_value;

    if (select_id) {
        printf("[IEC104] SELECT server=%u type=%d IOA=%lu\n",
               object_id,
               select_id->eTypeID,
               (unsigned long)select_id->u32IOA);
    }

    return 0;
}

static Integer16 cbCancel(Unsigned16 object_id,
                          enum eOperationFlag operation,
                          struct sIEC104DataAttributeID *cancel_id,
                          struct sIEC104DataAttributeData *cancel_value,
                          struct sIEC104CommandParameters *cancel_params,
                          tErrorValue *error_value) {
    (void)object_id;
    (void)operation;
    (void)cancel_value;
    (void)cancel_params;
    (void)error_value;

    if (cancel_id) {
        printf("[IEC104] CANCEL type=%d IOA=%lu\n",
               cancel_id->eTypeID,
               (unsigned long)cancel_id->u32IOA);
    }

    return 0;
}

static Integer16 cbRead(Unsigned16 object_id,
                        struct sIEC104DataAttributeID *read_id,
                        struct sIEC104DataAttributeData *read_value,
                        struct sIEC104ReadParameters *read_params,
                        tErrorValue *error_value) {
    (void)object_id;
    (void)read_value;
    (void)read_params;
    (void)error_value;

    if (read_id) {
        printf("[IEC104] READ type=%d IOA=%lu\n",
               read_id->eTypeID,
               (unsigned long)read_id->u32IOA);
    }

    return 0;
}

static Integer16 cbWrite(Unsigned16 object_id,
                         struct sIEC104DataAttributeID *write_id,
                         struct sIEC104DataAttributeData *write_value,
                         struct sIEC104WriteParameters *write_params,
                         tErrorValue *error_value) {
    (void)object_id;
    (void)write_value;
    (void)write_params;
    (void)error_value;

    if (write_id) {
        printf("[IEC104] WRITE type=%d IOA=%lu\n",
               write_id->eTypeID,
               (unsigned long)write_id->u32IOA);
    }

    return 0;
}

/* Đếm số object phục vụ trên server_index (mapping có ioa[server_index] >= 0). */
static int count_objects_for_server(const IoaMapping *maps, int map_count, int server_index) {
    int n = 0;
    for (int i = 0; i < map_count; i++) {
        if (maps[i].used && maps[i].ioa[server_index] >= 0) n++;
    }
    return n;
}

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
                              int ioa_size) {
    if (server_index < 0 || server_index >= MAX_SERVERS) {
        printf("[IEC104] Invalid server_index=%d\n", server_index);
        return -1;
    }

    Integer16 error_code = 0;
    tErrorValue error_value = 0;

    struct sIEC104Parameters params;
    struct sIEC104ConfigurationParameters config;

    memset(&params, 0, sizeof(params));
    memset(&config, 0, sizeof(config));

    params.eAppFlag = APP_SERVER;
    params.u32Options = APP_OPTION_NONE;
    params.u16ObjectId = (Unsigned16)server_index;   /* để callback biết server nào */
    params.ptReadCallback = cbRead;
    params.ptWriteCallback = cbWrite;
    params.ptUpdateCallback = NULL;
    params.ptSelectCallback = cbSelect;
    params.ptOperateCallback = cbOperate;
    params.ptCancelCallback = cbCancel;
    params.ptFreezeCallback = NULL;
    params.ptPulseEndActTermCallback = NULL;
    params.ptDebugCallback = NULL;
    params.ptParameterActCallback = NULL;
    params.ptDirectoryCallback = NULL;
    params.ptClientStatusCallback = NULL;
    params.ptServerStatusCallback = NULL;
    params.ptServerFileTransferCallback = NULL;

    IEC104Object server = IEC104Create(&params, &error_code, &error_value);
    if (server == NULL) {
        printf("[IEC104] IEC104Create failed server=%d error=%d value=%d\n",
               server_index, error_code, error_value);
        return -1;
    }

    /*
     * Bản header của bạn dùng sServerConParameters là struct trực tiếp,
     * không phải con trỏ psServerConParameters và không có u16MaxNumberofConnection.
     */
    config.sServerSet.sServerConParameters.i16k = (Integer16)window_k;
    config.sServerSet.sServerConParameters.i16w = (Integer16)window_w;
    config.sServerSet.sServerConParameters.u8t0 = (Unsigned8)t0;
    config.sServerSet.sServerConParameters.u8t1 = (Unsigned8)t1;
    config.sServerSet.sServerConParameters.u8t2 = (Unsigned8)t2;
    config.sServerSet.sServerConParameters.u16t3 = (Unsigned16)t3;
    config.sServerSet.sServerConParameters.u16EventBufferSize = (Unsigned16)event_buffer_size;
    config.sServerSet.sServerConParameters.u32ClockSyncPeriod = 0;
    config.sServerSet.sServerConParameters.bGenerateACTTERMrespond = TRUE;

    strcpy((char *)config.sServerSet.sServerConParameters.ai8SourceIPAddress, ip);
    config.sServerSet.sServerConParameters.u16PortNumber = (Unsigned16)port;
    config.sServerSet.sServerConParameters.bEnableRedundancy = FALSE;

    strcpy((char *)config.sServerSet.sServerConParameters.ai8RedundSourceIPAddress, ip);
    strcpy((char *)config.sServerSet.sServerConParameters.ai8RedundRemoteIPAddress, "0.0.0.0");
    config.sServerSet.sServerConParameters.u16RedundPortNumber = 2400;

    config.sServerSet.sServerConParameters.u16MaxNumberofRemoteConnection = 1;
    config.sServerSet.sServerConParameters.psServerRemoteIPAddressList =
        calloc(1, sizeof(struct sIEC104ServerRemoteIPAddressList));
    if (!config.sServerSet.sServerConParameters.psServerRemoteIPAddressList) {
        printf("[IEC104] Cannot allocate remote IP list\n");
        goto fail;
    }
    strcpy((char *)config.sServerSet.sServerConParameters.psServerRemoteIPAddressList[0].ai8RemoteIPAddress,
           (remote_ip && remote_ip[0]) ? remote_ip : "0.0.0.0");

    config.sServerSet.sDebug.u32DebugOptions = DEBUG_OPTION_ERROR | DEBUG_OPTION_TX | DEBUG_OPTION_RX;

    config.sServerSet.bEnablefileftransfer = FALSE;
    config.sServerSet.u16MaxFilesInDirectory = 10;
    config.sServerSet.bEnableDoubleTransmission = FALSE;

    config.sServerSet.u8TotalNumberofStations = 1;
    config.sServerSet.au16CommonAddress[0] = (Unsigned16)common_address;

    config.sServerSet.benabaleUTCtime = FALSE;
    config.sServerSet.bTransmitSpontMeasuredValue = TRUE;
    config.sServerSet.bTransmitInterrogationMeasuredValue = TRUE;
    config.sServerSet.bTransmitBackScanMeasuredValue = TRUE;

    config.sServerSet.u16ShortPulseTime = 5000;
    config.sServerSet.u16LongPulseTime = 20000;
    config.sServerSet.bServerInitiateTCPconnection = FALSE;
    config.sServerSet.u8InitialdatabaseQualityFlag = 0;
    config.sServerSet.bUpdateCheckTimestamp = FALSE;
    config.sServerSet.bSequencebitSet = FALSE;

    /* COT size: SDK chỉ hỗ trợ 1 hoặc 2 byte. Giá trị khác -> mặc định 2 byte. */
    if (cot_size == 1) {
        config.sServerSet.eCOTsize = COT_ONE_BYTE;
    } else {
        if (cot_size != 2) {
            printf("[IEC104] cot_size=%d không hợp lệ, dùng mặc định 2 byte\n", cot_size);
        }
        config.sServerSet.eCOTsize = COT_TWO_BYTE;
    }

    /*
     * ASDU (Common Address) size và IOA size bị CỐ ĐỊNH bởi chuẩn IEC 60870-5-104
     * và bởi Freyr SDK (Common Address = Unsigned16 = 2 byte, IOA = Unsigned32/24-bit
     * = 3 byte). Không có trường nào trong SDK để thay đổi. Ở đây chỉ validate để
     * cảnh báo nếu người dùng cấu hình sai, KHÔNG đổi được hành vi truyền thông.
     */
    if (asdu_size != 2) {
        printf("[IEC104] CẢNH BÁO: asdu_size=%d không được hỗ trợ, SDK cố định 2 byte\n",
               asdu_size);
    }
    if (ioa_size != 3) {
        printf("[IEC104] CẢNH BÁO: ioa_size=%d không được hỗ trợ, SDK cố định 3 byte\n",
               ioa_size);
    }

    /*
     * Sinh danh sách object cho RIÊNG server này từ ioa_mapping.csv: chỉ lấy
     * các mapping có cột IOA của server_index >= 0, dùng đúng IOA của server đó.
     */
    const IoaMapping *maps = ioa_mapping_get_all();
    int map_count = ioa_mapping_count();

    int obj_count = count_objects_for_server(maps, map_count, server_index);
    if (obj_count <= 0) {
        printf("[IEC104] Server %d: no objects mapped, cannot build\n", server_index);
        goto fail;
    }

    config.sServerSet.u16NoofObject = (Unsigned16)obj_count;
    config.sServerSet.psIEC104Objects =
        calloc(obj_count, sizeof(struct sIEC104Object));

    if (!config.sServerSet.psIEC104Objects) {
        printf("[IEC104] Cannot allocate IEC104 objects\n");
        goto fail;
    }

    int oi = 0;
    for (int i = 0; i < map_count; i++) {
        if (!maps[i].used || maps[i].ioa[server_index] < 0) continue;

        int is_command = (maps[i].direction == MAP_DIR_COMMAND) ? 1 : 0;
        char name[APP_OBJNAMESIZE];

        snprintf(name, sizeof(name), "%s_%d",
                 ioa_type_to_string(maps[i].type_id), maps[i].ioa[server_index]);

        add_object(&config.sServerSet.psIEC104Objects[oi],
                   name,
                   (int)maps[i].type_id,
                   maps[i].ioa[server_index],
                   common_address,
                   is_command);
        oi++;
    }

    error_code = IEC104LoadConfiguration(server, &config, &error_value);

    /*
     * SDK đã sao chép nội dung config khi LoadConfiguration, nên giải phóng
     * các buffer cấp phát tạm ở đây cho cả nhánh thành công lẫn thất bại.
     */
    free(config.sServerSet.sServerConParameters.psServerRemoteIPAddressList);
    config.sServerSet.sServerConParameters.psServerRemoteIPAddressList = NULL;
    free(config.sServerSet.psIEC104Objects);
    config.sServerSet.psIEC104Objects = NULL;

    if (error_code != 0) {
        printf("[IEC104] IEC104LoadConfiguration failed server=%d error=%d value=%d\n",
               server_index, error_code, error_value);
        goto fail;
    }

    error_code = IEC104Start(server, &error_value);
    if (error_code != 0) {
        printf("[IEC104] IEC104Start failed server=%d error=%d value=%d\n",
               server_index, error_code, error_value);
        goto fail;
    }

    g_server[server_index] = server;

    printf("[IEC104] Server %d started at %s:%d CA=%d allow_master=%s (%d objects)\n",
           server_index, ip, port, common_address,
           (remote_ip && remote_ip[0]) ? remote_ip : "0.0.0.0", obj_count);
    printf("[IEC104] Library version: %s\n", IEC104GetLibraryVersion());

    return 0;

fail:
    free(config.sServerSet.sServerConParameters.psServerRemoteIPAddressList);
    free(config.sServerSet.psIEC104Objects);
    if (server) {
        IEC104Free(server, &error_value);
    }
    return -1;
}

int freyr_iec104_stop_server(int server_index) {
    if (server_index < 0 || server_index >= MAX_SERVERS) return -1;
    if (!g_server[server_index]) return 0;

    Integer16 error_code;
    tErrorValue error_value = 0;

    error_code = IEC104Stop(g_server[server_index], &error_value);
    if (error_code != 0) {
        printf("[IEC104] IEC104Stop server=%d failed error=%d value=%d\n",
               server_index, error_code, error_value);
    }

    error_code = IEC104Free(g_server[server_index], &error_value);
    if (error_code != 0) {
        printf("[IEC104] IEC104Free server=%d failed error=%d value=%d\n",
               server_index, error_code, error_value);
    }

    g_server[server_index] = NULL;
    return 0;
}

void freyr_iec104_stop_all(void) {
    for (int s = 0; s < MAX_SERVERS; s++) {
        freyr_iec104_stop_server(s);
    }
}

int freyr_update_single_point(int server_index, int common_address, int ioa, int type_id, int value, int gen_event) {
    if (server_index < 0 || server_index >= MAX_SERVERS || !g_server[server_index]) return -1;

    Integer16 error_code = 0;
    tErrorValue error_value = 0;

    struct sIEC104DataAttributeID id;
    struct sIEC104DataAttributeData data;
    Unsigned8 v = value ? 1 : 0;

    memset(&id, 0, sizeof(id));
    memset(&data, 0, sizeof(data));

    id.eTypeID = freyr_type_from_int(type_id);
    id.u32IOA = (Unsigned32)ioa;
    id.u16CommonAddress = (Unsigned16)common_address;
    id.pvUserData = NULL;

    data.tQuality = GD;
    fill_time(&data);
    data.pvData = &v;
    data.eDataType = SINGLE_POINT_DATA;
    /*
     * Trong ví dụ Freyr họ dùng DOUBLE_POINT_SIZE cho SINGLE_POINT_DATA.
     * Vì vậy để bám SDK, tạm dùng DOUBLE_POINT_SIZE.
     */
    data.eDataSize = DOUBLE_POINT_SIZE;

    error_code = IEC104Update(g_server[server_index], gen_event ? TRUE : FALSE, &id, &data, 1, &error_value);
    if (error_code != 0) {
        printf("[IEC104] Update single point failed server=%d IOA=%d type=%d error=%d value=%d\n",
               server_index, ioa, type_id, error_code, error_value);
        return -1;
    }

    printf("[IEC104] TX single point server=%d IOA=%d type=%d value=%d\n", server_index, ioa, type_id, value);
    return 0;
}

int freyr_update_double_point(int server_index, int common_address, int ioa, int type_id, int value, int gen_event) {
    if (server_index < 0 || server_index >= MAX_SERVERS || !g_server[server_index]) return -1;

    Integer16 error_code = 0;
    tErrorValue error_value = 0;

    struct sIEC104DataAttributeID id;
    struct sIEC104DataAttributeData data;
    Unsigned8 v = (Unsigned8)value;

    memset(&id, 0, sizeof(id));
    memset(&data, 0, sizeof(data));

    id.eTypeID = freyr_type_from_int(type_id);
    id.u32IOA = (Unsigned32)ioa;
    id.u16CommonAddress = (Unsigned16)common_address;
    id.pvUserData = NULL;

    data.tQuality = GD;
    fill_time(&data);
    data.pvData = &v;
    data.eDataType = DOUBLE_POINT_DATA;
    data.eDataSize = DOUBLE_POINT_SIZE;

    error_code = IEC104Update(g_server[server_index], gen_event ? TRUE : FALSE, &id, &data, 1, &error_value);
    if (error_code != 0) {
        printf("[IEC104] Update double point failed server=%d IOA=%d type=%d error=%d value=%d\n",
               server_index, ioa, type_id, error_code, error_value);
        return -1;
    }

    printf("[IEC104] TX double point server=%d IOA=%d type=%d value=%d\n", server_index, ioa, type_id, value);
    return 0;
}

int freyr_update_float_point(int server_index, int common_address, int ioa, int type_id, float value, int gen_event) {
    if (server_index < 0 || server_index >= MAX_SERVERS || !g_server[server_index]) return -1;

    Integer16 error_code = 0;
    tErrorValue error_value = 0;

    struct sIEC104DataAttributeID id;
    struct sIEC104DataAttributeData data;
    Float32 v = (Float32)value;

    memset(&id, 0, sizeof(id));
    memset(&data, 0, sizeof(data));

    id.eTypeID = freyr_type_from_int(type_id);
    id.u32IOA = (Unsigned32)ioa;
    id.u16CommonAddress = (Unsigned16)common_address;
    id.pvUserData = NULL;

    data.tQuality = GD;
    fill_time(&data);
    data.pvData = &v;
    data.eDataType = FLOAT32_DATA;
    data.eDataSize = FLOAT32_SIZE;

    error_code = IEC104Update(g_server[server_index], gen_event ? TRUE : FALSE, &id, &data, 1, &error_value);
    if (error_code != 0) {
        printf("[IEC104] Update float point failed server=%d IOA=%d type=%d error=%d value=%d\n",
               server_index, ioa, type_id, error_code, error_value);
        return -1;
    }

    printf("[IEC104] TX float point server=%d IOA=%d type=%d value=%f\n", server_index, ioa, type_id, value);
    return 0;
}
