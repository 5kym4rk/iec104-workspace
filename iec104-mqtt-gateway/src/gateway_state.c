#include "gateway_state.h"

#include <string.h>
#include <pthread.h>

static PointState g_points[MAX_POINTS];
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;

static PointState *find_or_create(int ioa) {
    for (int i = 0; i < MAX_POINTS; i++) {
        if (g_points[i].used && g_points[i].ioa == ioa) {
            return &g_points[i];
        }
    }

    for (int i = 0; i < MAX_POINTS; i++) {
        if (!g_points[i].used) {
            memset(&g_points[i], 0, sizeof(g_points[i]));
            g_points[i].used = 1;
            g_points[i].ioa = ioa;
            return &g_points[i];
        }
    }

    return 0;
}

void state_init(void) {
    pthread_mutex_lock(&g_lock);
    memset(g_points, 0, sizeof(g_points));
    pthread_mutex_unlock(&g_lock);
}

void state_set_bool(int ioa, int value) {
    pthread_mutex_lock(&g_lock);
    PointState *p = find_or_create(ioa);
    if (p) {
        p->value_type = POINT_BOOL;
        p->bool_value = value ? 1 : 0;
    }
    pthread_mutex_unlock(&g_lock);
}

void state_set_double(int ioa, int value) {
    pthread_mutex_lock(&g_lock);
    PointState *p = find_or_create(ioa);
    if (p) {
        p->value_type = POINT_DOUBLE;
        p->double_value = value;
    }
    pthread_mutex_unlock(&g_lock);
}

void state_set_float(int ioa, float value) {
    pthread_mutex_lock(&g_lock);
    PointState *p = find_or_create(ioa);
    if (p) {
        p->value_type = POINT_FLOAT;
        p->float_value = value;
    }
    pthread_mutex_unlock(&g_lock);
}

int state_get_bool(int ioa, int *value) {
    int found = 0;
    pthread_mutex_lock(&g_lock);
    for (int i = 0; i < MAX_POINTS; i++) {
        if (g_points[i].used && g_points[i].ioa == ioa && g_points[i].value_type == POINT_BOOL) {
            *value = g_points[i].bool_value;
            found = 1;
            break;
        }
    }
    pthread_mutex_unlock(&g_lock);
    return found;
}

int state_get_double(int ioa, int *value) {
    int found = 0;
    pthread_mutex_lock(&g_lock);
    for (int i = 0; i < MAX_POINTS; i++) {
        if (g_points[i].used && g_points[i].ioa == ioa && g_points[i].value_type == POINT_DOUBLE) {
            *value = g_points[i].double_value;
            found = 1;
            break;
        }
    }
    pthread_mutex_unlock(&g_lock);
    return found;
}

int state_get_float(int ioa, float *value) {
    int found = 0;
    pthread_mutex_lock(&g_lock);
    for (int i = 0; i < MAX_POINTS; i++) {
        if (g_points[i].used && g_points[i].ioa == ioa && g_points[i].value_type == POINT_FLOAT) {
            *value = g_points[i].float_value;
            found = 1;
            break;
        }
    }
    pthread_mutex_unlock(&g_lock);
    return found;
}
