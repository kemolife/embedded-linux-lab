/* Print CAN frames with ID 0x100..0x1FF: can_recv vcan0 */
#include <linux/can.h>
#include <linux/can/raw.h>
#include <net/if.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

int main(int argc, char **argv)
{
	const char *ifname = argc > 1 ? argv[1] : "vcan0";

	int s = socket(PF_CAN, SOCK_RAW, CAN_RAW);
	if (s < 0) {
		perror("socket");
		return 1;
	}

	/* A frame passes if (its ID & mask) == (can_id & mask) */
	struct can_filter filter = { .can_id = 0x100, .can_mask = 0x700 };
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

		if (read(s, &frame, sizeof(frame)) != sizeof(frame)) {
			perror("read");
			return 1;
		}
		printf("ID 0x%03X, %d bytes:", frame.can_id & CAN_SFF_MASK, frame.can_dlc);
		for (int i = 0; i < frame.can_dlc; i++)
			printf(" %02X", frame.data[i]);
		printf("\n");
		fflush(stdout);
	}
}
