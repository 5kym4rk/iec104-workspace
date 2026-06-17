#include "gateway_config.h"
#include "gateway_state.h"
#include "ioa_mapping.h"
#include "mqtt_bridge.h"
#include "iec104_gateway.h"

#include <stdio.h>
#include <signal.h>
#include <unistd.h>

static volatile int g_running = 1;

static void handle_signal(int sig) {
    (void)sig;
    g_running = 0;
}

int main(void) {
    GatewayConfig cfg;

    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);

    printf("=============================================\n");
    printf(" IEC104 MQTT Gateway - FreyrSCADA Linux SDK\n");
    printf("=============================================\n");

    gateway_config_load("config/gateway.ini", &cfg);
    gateway_config_print(&cfg);

    state_init();

    if (ioa_mapping_load("config/ioa_mapping.csv", cfg.server_count) <= 0) {
        printf("[MAIN] Failed to load IOA mapping\n");
        return 1;
    }

    if (mqtt_bridge_start(cfg.mqtt_host,
                          cfg.mqtt_port,
                          cfg.mqtt_client_id,
                          cfg.mqtt_subscribe_topic) != 0) {
        printf("[MAIN] MQTT start failed\n");
        return 1;
    }

    if (iec104_gateway_start(&cfg) != 0) {
        printf("[MAIN] IEC104 gateway start failed\n");
        mqtt_bridge_stop();
        return 1;
    }

    printf("[MAIN] Gateway running. Press Ctrl+C to stop.\n");

    while (g_running) {
        sleep(1);
    }

    printf("[MAIN] Stopping...\n");
    iec104_gateway_stop();
    mqtt_bridge_stop();

    printf("[MAIN] Stopped\n");
    return 0;
}
