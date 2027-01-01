#include <errno.h>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <net/if.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>

#define TEMP_CAN_ID 0x110

/* CAN payload holds signed temperature in tenths of a degree, big-endian. */
static int16_t decode_temperature(const uint8_t *data)
{
	return (int16_t)((data[0] << 8) | data[1]);
}

int main(int argc, char **argv)
{
	const char *ifname = argc > 1 ? argv[1] : "vcan0";

	int s = socket(PF_CAN, SOCK_RAW, CAN_RAW);
	if (s < 0) {
		perror("socket");
		return 1;
	}

	/*
	 * A frame passes if (its ID & mask) == (can_id & mask).
	 * Compare all 11 ID bits; the two flags also reject extended and remote frames.
	 */
	struct can_filter filter = {
		.can_id = TEMP_CAN_ID,
		.can_mask = CAN_EFF_FLAG | CAN_RTR_FLAG | CAN_SFF_MASK,
	};
	if (setsockopt(s, SOL_CAN_RAW, CAN_RAW_FILTER, &filter, sizeof(filter)) < 0) {
		perror("filter");
		return 1;   
	}

	struct sockaddr_can addr = {
		.can_family = AF_CAN,
		.can_ifindex = if_nametoindex(ifname),
	};
	if (!addr.can_ifindex || bind(s, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
		perror(ifname);
		return 1;
	}

	for (;;) {
        struct can_frame frame;
        
		ssize_t n = read(s, &frame, sizeof(frame));
		if (n < 0) {
			if (errno == EINTR)
				continue;
			perror("read");
			close(s);
			return EXIT_FAILURE;
		}
		if (n != CAN_MTU || frame.can_dlc < 2)
			continue;

		int16_t tenths = decode_temperature(frame.data);
		printf("%.1f C\n", tenths / 10.0);
		fflush(stdout);
	}
}
