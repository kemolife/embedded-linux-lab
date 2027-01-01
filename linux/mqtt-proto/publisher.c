/* Packs a Reading with protobuf-c and publishes it over MQTT, once a second. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <mosquitto.h>
#include "sensor.pb-c.h"

#define TOPIC "sensors/kitchen"
#define COUNT 5

static void check(int rc, const char *what)
{
    if (rc != MOSQ_ERR_SUCCESS) {
        fprintf(stderr, "%s: %s\n", what, mosquitto_strerror(rc));
        exit(EXIT_FAILURE);
    }
}

int main(void)
{
    mosquitto_lib_init();

    struct mosquitto *client = mosquitto_new("publisher", true, NULL);
    if (client == NULL) {
        perror("mosquitto_new");
        return EXIT_FAILURE;
    }
    check(mosquitto_connect(client, "localhost", 1883, 60), "connect");
    check(mosquitto_loop_start(client), "loop_start"); /* network thread */

    for (uint32_t seq = 1; seq <= COUNT; seq++) {
        Reading msg = READING__INIT;
        msg.sensor = "kitchen";
        msg.temperature = 21.0f + 0.5f * seq; /* fake sensor */
        msg.seq = seq;

        uint8_t buf[64];
        size_t len = reading__get_packed_size(&msg);
        if (len > sizeof buf) {
            fprintf(stderr, "message too big: %zu bytes\n", len);
            return EXIT_FAILURE;
        }
        reading__pack(&msg, buf);

        check(mosquitto_publish(client, NULL, TOPIC, (int)len, buf, 1, false), "publish");
        printf("sent seq=%u temp=%.1f (%zu bytes)\n", seq, msg.temperature, len);
        sleep(1);
    }

    mosquitto_disconnect(client);
    mosquitto_loop_stop(client, false);
    mosquitto_destroy(client);
    mosquitto_lib_cleanup();
    return EXIT_SUCCESS;
}
