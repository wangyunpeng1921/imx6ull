#include <stdio.h>
#include <linux/input.h>
#include <fcntl.h>
#include <unistd.h>

int main() {
    int fd = open("/dev/input/event2", O_RDONLY);
    if (fd < 0) {
        perror("Failed to open device");
        return -1;
    }

    struct input_event ev;
    while (1) {
        read(fd, &ev, sizeof(ev));
        if (ev.type == EV_KEY) {
            printf("按键码: %d, 状态: %s\n", ev.code, ev.value ? "按下" : "松开");
        }
    }
    close(fd);
    return 0;
}