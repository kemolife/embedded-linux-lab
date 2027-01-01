#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <net/if.h>
#include <sys/socket.h>
#include <linux/can.h>
#include <linux/can/raw.h>

#include <mosquitto.h>
#include "sensor.pb-c.h"

#define TEMP_CAN_ID 0x110

static volatile sig_atomic_t running = 1;

static void stop_gateway(int signo)
{
    (void)signo;
    running = 0;
}

static const char *publish_result(int result)
{
    switch (result) {
    case MOSQ_ERR_SUCCESS:
        return "ok";
    case MOSQ_ERR_NO_CONN:
        return "not connected";
    default:
        return mosquitto_strerror(result);
    }
}

static int16_t decoder(const uint8_t *data)
{
	return (int16_t)((data[0] << 8) | data[1]);
}

static void gateway_close(struct mosquitto *mosq)
{
    mosquitto_loop_stop(mosq, true);
    mosquitto_destroy(mosq);
    mosquitto_lib_cleanup();
}

int main(int argc, char **argv)
{
    const char *ifname = argc > 1 ? argv[1] : "vcan0";

    struct can_frame frame;
    struct mosquitto *mosq;
    uint32_t seq = 0;
    int can_s;
    
    struct sigaction sa = {
        .sa_handler = stop_gateway,
        .sa_flags = 0
    };

    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    mosquitto_lib_init();
    mosq = mosquitto_new("gateway-can-0x110", true, NULL);
    if (mosq == NULL) {
        fprintf(stderr, "gateway: cannot create MQTT client: %s\n", strerror(errno));
        mosquitto_lib_cleanup();
        return EXIT_FAILURE;
    }

    if (mosquitto_connect_async(mosq, "localhost", 1883, 10) != MOSQ_ERR_SUCCESS)
        fprintf(stderr, "gateway: initial broker connection failed; will retry\n");

    if (mosquitto_loop_start(mosq) != MOSQ_ERR_SUCCESS) {
        fprintf(stderr, "gateway: cannot start MQTT loop\n");
        mosquitto_destroy(mosq);
        mosquitto_lib_cleanup();
        return EXIT_FAILURE;
    }

    can_s = socket(PF_CAN, SOCK_RAW, CAN_RAW);
    if (can_s < 0) {
        perror("gateway: socket");
        gateway_close(mosq);
        return EXIT_FAILURE;
    }

    struct sockaddr_can addr = {
		.can_family = AF_CAN,
		.can_ifindex = if_nametoindex(ifname),
	};

    if (!addr.can_ifindex || bind(can_s, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        fprintf(stderr, "gateway: interface %s not found\n", ifname);
        close(can_s);
        gateway_close(mosq);
        return EXIT_FAILURE;
    }

    struct can_filter filter = {
        .can_id = TEMP_CAN_ID,
        .can_mask = CAN_EFF_FLAG | CAN_RTR_FLAG | CAN_SFF_MASK
    };

    if (setsockopt(can_s, SOL_CAN_RAW, CAN_RAW_FILTER,
                   &filter, sizeof(filter)) < 0) {
        perror("gateway: setsockopt(CAN_RAW_FILTER)");
        close(can_s);
        gateway_close(mosq);
        return EXIT_FAILURE;
    }

    while (running) {
        ssize_t received = read(can_s, &frame, sizeof(frame));

        if (received < 0) {
            if (errno == EINTR)
                continue;
            perror("gateway: read");
            break;
        }

        if (frame.can_dlc < 2)
            continue;

        int16_t raw = decoder(frame.data);
        Reading msg = READING__INIT;
        uint8_t *payload;

        seq++;
        msg.sensor = "can-0x110";
        msg.temperature = (float)raw / 10.0f;
        msg.seq = seq;

        size_t length = reading__get_packed_size(&msg);
        payload = malloc(length);
        if (payload == NULL) {
            fprintf(stderr, "gateway: frame publish: memory allocation failed\n");
            continue;
        }

        reading__pack(&msg, payload);
        int publish_result_code = mosquitto_publish(mosq, NULL, "sensors/can",
                                                    (int)length, payload, 1, false);
        printf("frame publish: %s (seq=%u)\n",
               publish_result(publish_result_code), seq);
        fflush(stdout);
        free(payload);
    }

    close(can_s);
    mosquitto_disconnect(mosq);
    gateway_close(mosq);
    return EXIT_SUCCESS;
}
