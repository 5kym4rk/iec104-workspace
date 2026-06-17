#include "mqtt_bridge.h"

#include "iec104_gateway.h"
#include "ioa_mapping.h"

#include <mosquitto.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct mosquitto *g_mosq = NULL;

static void on_connect(struct mosquitto *m, void *obj, int rc) {
    const char *sub_topic = (const char *)obj;

    if (rc == 0) {
        printf("[MQTT] Connected\n");
        mosquitto_subscribe(m, NULL, sub_topic, 0);
        printf("[MQTT] Subscribed: %s\n", sub_topic);
    } else {
        printf("[MQTT] Connect failed rc=%d\n", rc);
    }
}

static void on_disconnect(struct mosquitto *m, void *obj, int rc) {
    (void)m;
    (void)obj;
    printf("[MQTT] Disconnected rc=%d\n", rc);
}

static void on_message(struct mosquitto *m, void *obj, const struct mosquitto_message *msg) {
    (void)m;
    (void)obj;

    if (!msg || !msg->topic || !msg->payload) return;

    /* Chỉ xử lý topic có trong ioa_mapping.csv. Bỏ qua im lặng phần còn lại
     * để tránh nhiễu log do subscribe wildcard. */
    const IoaMapping *map = ioa_mapping_find_by_topic(msg->topic);
    if (!map) {
        return;
    }

    char payload[256];
    memset(payload, 0, sizeof(payload));

    int len = msg->payloadlen;
    if (len >= (int)sizeof(payload)) len = sizeof(payload) - 1;

    memcpy(payload, msg->payload, len);
    payload[len] = '\0';

    printf("[MQTT] RX topic=%s payload=%s\n", msg->topic, payload);

    iec104_gateway_on_mqtt_value(map, payload);
}

int mqtt_bridge_start(const char *host, int port, const char *client_id, const char *subscribe_topic) {
    mosquitto_lib_init();

    g_mosq = mosquitto_new(client_id, true, (void *)subscribe_topic);
    if (!g_mosq) {
        printf("[MQTT] mosquitto_new failed\n");
        return -1;
    }

    mosquitto_connect_callback_set(g_mosq, on_connect);
    mosquitto_disconnect_callback_set(g_mosq, on_disconnect);
    mosquitto_message_callback_set(g_mosq, on_message);

    int rc = mosquitto_connect(g_mosq, host, port, 60);
    if (rc != MOSQ_ERR_SUCCESS) {
        printf("[MQTT] Cannot connect to %s:%d rc=%d\n", host, port, rc);
        return -1;
    }

    rc = mosquitto_loop_start(g_mosq);
    if (rc != MOSQ_ERR_SUCCESS) {
        printf("[MQTT] mosquitto_loop_start failed rc=%d\n", rc);
        return -1;
    }

    return 0;
}

void mqtt_bridge_stop(void) {
    if (g_mosq) {
        mosquitto_loop_stop(g_mosq, true);
        mosquitto_disconnect(g_mosq);
        mosquitto_destroy(g_mosq);
        g_mosq = NULL;
    }
    mosquitto_lib_cleanup();
}

int mqtt_publish_command_by_topic(const char *topic, const char *payload) {
    if (!g_mosq) {
        printf("[MQTT] Not initialized\n");
        return -1;
    }

    printf("[MQTT] TX topic=%s payload=%s\n", topic, payload);

    int rc = mosquitto_publish(g_mosq, NULL, topic,
                               (int)strlen(payload), payload,
                               0, false);
    if (rc != MOSQ_ERR_SUCCESS) {
        printf("[MQTT] Publish failed rc=%d\n", rc);
        return -1;
    }

    return 0;
}

int mqtt_publish_command(int server_index, int ioa, const char *payload) {
    const IoaMapping *map =
        ioa_mapping_find_by_server_ioa(server_index, ioa, MAP_DIR_COMMAND);
    if (!map) {
        printf("[MQTT] No command mapping for server=%d IOA=%d\n", server_index, ioa);
        return -1;
    }

    return mqtt_publish_command_by_topic(map->mqtt_topic, payload);
}
