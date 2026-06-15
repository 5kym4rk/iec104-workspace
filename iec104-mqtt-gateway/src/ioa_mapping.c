#include "ioa_mapping.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

static IoaMapping g_maps[MAX_IOA_MAPPINGS];
static int g_count = 0;

static void trim(char *s) {
    char *p = s;
    while (isspace((unsigned char)*p)) p++;
    if (p != s) memmove(s, p, strlen(p) + 1);

    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) {
        s[n - 1] = '\0';
        n--;
    }
}

IecTypeId ioa_type_from_string(const char *s) {
    if (strcmp(s, "M_SP_NA_1") == 0) return IEC_TYPE_M_SP_NA_1;
    if (strcmp(s, "M_DP_NA_1") == 0) return IEC_TYPE_M_DP_NA_1;
    if (strcmp(s, "M_ME_NC_1") == 0) return IEC_TYPE_M_ME_NC_1;
    if (strcmp(s, "M_SP_TB_1") == 0) return IEC_TYPE_M_SP_TB_1;
    if (strcmp(s, "M_DP_TB_1") == 0) return IEC_TYPE_M_DP_TB_1;
    if (strcmp(s, "M_ME_TF_1") == 0) return IEC_TYPE_M_ME_TF_1;
    if (strcmp(s, "C_SC_NA_1") == 0) return IEC_TYPE_C_SC_NA_1;
    if (strcmp(s, "C_DC_NA_1") == 0) return IEC_TYPE_C_DC_NA_1;
    if (strcmp(s, "C_SE_NA_1") == 0) return IEC_TYPE_C_SE_NA_1;
    if (strcmp(s, "C_SE_NC_1") == 0) return IEC_TYPE_C_SE_NC_1;
    return IEC_TYPE_UNKNOWN;
}

const char *ioa_type_to_string(IecTypeId type_id) {
    switch (type_id) {
        case IEC_TYPE_M_SP_NA_1: return "M_SP_NA_1";
        case IEC_TYPE_M_DP_NA_1: return "M_DP_NA_1";
        case IEC_TYPE_M_ME_NC_1: return "M_ME_NC_1";
        case IEC_TYPE_M_SP_TB_1: return "M_SP_TB_1";
        case IEC_TYPE_M_DP_TB_1: return "M_DP_TB_1";
        case IEC_TYPE_M_ME_TF_1: return "M_ME_TF_1";
        case IEC_TYPE_C_SC_NA_1: return "C_SC_NA_1";
        case IEC_TYPE_C_DC_NA_1: return "C_DC_NA_1";
        case IEC_TYPE_C_SE_NA_1: return "C_SE_NA_1";
        case IEC_TYPE_C_SE_NC_1: return "C_SE_NC_1";
        default: return "UNKNOWN";
    }
}

static MappingDirection direction_from_string(const char *s) {
    if (strcmp(s, "monitor") == 0) return MAP_DIR_MONITOR;
    if (strcmp(s, "command") == 0) return MAP_DIR_COMMAND;
    return MAP_DIR_UNKNOWN;
}

int ioa_mapping_load(const char *path) {
    memset(g_maps, 0, sizeof(g_maps));
    g_count = 0;

    FILE *f = fopen(path, "r");
    if (!f) {
        printf("[MAPPING] Cannot open %s\n", path);
        return -1;
    }

    char line[1024];
    int line_no = 0;

    while (fgets(line, sizeof(line), f)) {
        line_no++;
        trim(line);

        if (line[0] == '\0' || line[0] == '#') continue;
        if (line_no == 1 && strstr(line, "ioa,type") != NULL) continue;

        char *ioa_s = strtok(line, ",");
        char *type_s = strtok(NULL, ",");
        char *dir_s = strtok(NULL, ",");
        char *topic_s = strtok(NULL, ",");
        char *desc_s = strtok(NULL, "");

        if (!ioa_s || !type_s || !dir_s || !topic_s) {
            printf("[MAPPING] Skip invalid line %d\n", line_no);
            continue;
        }

        trim(ioa_s);
        trim(type_s);
        trim(dir_s);
        trim(topic_s);
        if (desc_s) trim(desc_s);

        if (g_count >= MAX_IOA_MAPPINGS) break;

        IoaMapping *m = &g_maps[g_count];
        m->used = 1;
        m->ioa = atoi(ioa_s);
        m->type_id = ioa_type_from_string(type_s);
        m->direction = direction_from_string(dir_s);
        snprintf(m->mqtt_topic, sizeof(m->mqtt_topic), "%s", topic_s);
        if (desc_s) snprintf(m->description, sizeof(m->description), "%s", desc_s);

        if (m->type_id == IEC_TYPE_UNKNOWN || m->direction == MAP_DIR_UNKNOWN) {
            printf("[MAPPING] Skip unknown type/direction at line %d\n", line_no);
            memset(m, 0, sizeof(*m));
            continue;
        }

        printf("[MAPPING] IOA=%d type=%s dir=%s topic=%s\n",
               m->ioa, ioa_type_to_string(m->type_id), dir_s, m->mqtt_topic);

        g_count++;
    }

    fclose(f);
    printf("[MAPPING] Loaded %d mappings\n", g_count);
    return g_count;
}

int ioa_mapping_count(void) {
    return g_count;
}

const IoaMapping *ioa_mapping_get_all(void) {
    return g_maps;
}

const IoaMapping *ioa_mapping_find_by_topic(const char *topic) {
    for (int i = 0; i < g_count; i++) {
        if (g_maps[i].used &&
            g_maps[i].direction == MAP_DIR_MONITOR &&
            strcmp(g_maps[i].mqtt_topic, topic) == 0) {
            return &g_maps[i];
        }
    }
    return NULL;
}

const IoaMapping *ioa_mapping_find_by_ioa(int ioa, MappingDirection direction) {
    for (int i = 0; i < g_count; i++) {
        if (g_maps[i].used &&
            g_maps[i].ioa == ioa &&
            g_maps[i].direction == direction) {
            return &g_maps[i];
        }
    }
    return NULL;
}
