#pragma once
#include <stdbool.h>

void ilot_mqtt_start(void);
bool ilot_mqtt_is_connected(void);

/* Publie sur <prefix>/<device_id>/<suffix>. suffix peut etre NULL. */
int ilot_mqtt_publish(const char *prefix, const char *suffix,
                      const char *payload, int qos, bool retain);
