#include <linux/can.h>
#include <net/if.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>

#define CAN_INTERFACE "vcan0"
#define CAN_ID 0x110

/* Integer tenths of a degree: 215 represents 21.5 degrees. */
/* Example output:
    ID 0x110, 2 bytes: 00 D7
    ID 0x110, 2 bytes: 00 DA
*/
static const int16_t fake_temperatures[] = {215, 218, 220, 217, 213, 210};

int main(void)
{
    int st = socket(PF_CAN, SOCK_RAW, CAN_RAW);
    if (st < 0) {
        perror("socket");
        return EXIT_FAILURE;
    }

    struct sockaddr_can addr = {
        .can_family = AF_CAN,
        .can_ifindex = if_nametoindex(CAN_INTERFACE)
    };
    if (!addr.can_ifindex || (bind(st, (struct sockaddr *)&addr, sizeof(addr)) < 0)) {
        perror("bind");
        return EXIT_FAILURE;
    }

    const size_t count = sizeof(fake_temperatures) / sizeof(fake_temperatures[0]);
    size_t index = 0;
    for (;;) {
        struct can_frame frame = {0};
        frame.can_id = CAN_ID;
        frame.can_dlc = sizeof(fake_temperatures[index]);
        frame.data[0] = (fake_temperatures[index] >> 8) & 0xFF;
        frame.data[1] = fake_temperatures[index] & 0xFF;

        if (write(st, &frame, sizeof(frame)) != sizeof(frame)) {
            perror("CAN write");
            close(st);
            return EXIT_FAILURE;
        }

        printf("ID 0x%03X, %d bytes: %02X %02X\n",
               frame.can_id & CAN_SFF_MASK,
               frame.can_dlc,
               frame.data[0],
               frame.data[1]
        );

        index = (index + 1) % count;
        sleep(1);
    }
}