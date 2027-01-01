#include <stdio.h>
#include <stdlib.h>
#include <mosquitto.h>
#include "sensor.pb-c.h"

#define TOPIC "sensors/#"

static void check(int rc, const char *what)
{
    if (rc != MOSQ_ERR_SUCCESS) {
        fprintf(stderr, "%s: %s\n", what, mosquitto_strerror(rc));
        exit(EXIT_FAILURE);
    }
}

static void on_connect(struct mosquitto *client, void *userdata, int rc)
{
    (void)userdata;
    if (rc != 0) {
        fprintf(stderr, "connect failed: %s\n", mosquitto_strerror(rc));
        exit(EXIT_FAILURE);
    }
    int ret = mosquitto_subscribe(client, NULL, TOPIC, 1);
    if (ret != MOSQ_ERR_SUCCESS) {
        fprintf(stderr, "subscribe failed: %s\n", mosquitto_strerror(ret));
        exit(EXIT_FAILURE);
    }
}

static void on_message(struct mosquitto *client, void *userdata, const struct mosquitto_message *msg)
{
    (void)userdata;
    (void)client;
    if (msg->payloadlen == 0) {
        fprintf(stderr, "empty message\n");
        return;
    }

    Reading *reading = reading__unpack(NULL, msg->payloadlen, msg->payload);
    if (reading == NULL) {
        fprintf(stderr, "failed to unpack message\n");
        return;
    }

    printf("received seq=%u temp=%.1f sensor=%s\n", reading->seq, reading->temperature, reading->sensor);
    reading__free_unpacked(reading, NULL);
}

int main(void)
{
    mosquitto_lib_init();

    struct mosquitto *client = mosquitto_new("subscriber", false, NULL);
    if (client == NULL) {
        perror("mosquitto_new");
        return EXIT_FAILURE;
    }
    mosquitto_connect_callback_set(client, on_connect);
    mosquitto_message_callback_set(client, on_message);
    check(mosquitto_connect(client, "localhost", 1883, 60), "connect");

    check(mosquitto_loop_forever(client, -1, 1), "loop_forever");
    
    mosquitto_destroy(client);
    mosquitto_lib_cleanup();

    return EXIT_SUCCESS;
}