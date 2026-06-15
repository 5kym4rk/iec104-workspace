#ifndef GATEWAY_STATE_H
#define GATEWAY_STATE_H

#define MAX_POINTS 512

typedef enum {
    POINT_EMPTY = 0,
    POINT_BOOL = 1,
    POINT_DOUBLE = 2,
    POINT_FLOAT = 3
} PointValueType;

typedef struct {
    int used;
    int ioa;
    PointValueType value_type;
    int bool_value;
    int double_value;
    float float_value;
} PointState;

void state_init(void);
void state_set_bool(int ioa, int value);
void state_set_double(int ioa, int value);
void state_set_float(int ioa, float value);

int state_get_bool(int ioa, int *value);
int state_get_double(int ioa, int *value);
int state_get_float(int ioa, float *value);

#endif
