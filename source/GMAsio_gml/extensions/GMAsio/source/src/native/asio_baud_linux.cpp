// Linux: any baud rate through termios2 / BOTHER. Its own file: <asm/termbits.h> clashes with <termios.h>.
#if defined(__linux__)
#include <asm/termbits.h>
#include <sys/ioctl.h>

namespace ax
{
    bool linux_set_custom_baud(int fd, int baud)
    {
        struct termios2 t;
        if (::ioctl(fd, TCGETS2, &t) != 0) return false;
        t.c_cflag &= ~CBAUD;
        t.c_cflag |= BOTHER;
        t.c_ispeed = (speed_t)baud;
        t.c_ospeed = (speed_t)baud;
        return ::ioctl(fd, TCSETS2, &t) == 0;
    }
}
#endif
