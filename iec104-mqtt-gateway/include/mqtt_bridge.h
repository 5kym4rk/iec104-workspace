#ifndef MQTT_BRIDGE_H
#define MQTT_BRIDGE_H

int mqtt_bridge_start(const char *host, int port, const char *client_id, const char *subscribe_topic);
void mqtt_bridge_stop(void);

int mqtt_publish_command(int server_index, int ioa, const char *payload);
int mqtt_publish_command_by_topic(const char *topic, const char *payload);

#endif
