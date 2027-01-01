/* Send one CAN frame: can_send vcan0 */
#include <linux/can.h>
#include <linux/can/raw.h>
#include <net/if.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int main(int argc, char **argv)
{
	const char *ifname = argc > 1 ? argv[1] : "vcan0";

	/* CAN is used like a network: a socket, but with no IP and no ports */
	int s = socket(PF_CAN, SOCK_RAW, CAN_RAW);
	if (s < 0) {
		perror("socket");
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

	/* The ID says what the message is, not who receives it */
	struct can_frame frame = { .can_id = 0x123, .can_dlc = 5 };
	memcpy(frame.data, "hello", 5); /* classic CAN: at most 8 bytes */

	if (write(s, &frame, sizeof(frame)) != sizeof(frame)) {
		perror("write");
		return 1;
	}
	close(s);
	return 0;
}
