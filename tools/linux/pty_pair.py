"""Two serial ports joined by a cable, made of pseudo terminals (what `socat pty,link=A pty,link=B` does; no install).

    python3 pty_pair.py /tmp/gmasio_a /tmp/gmasio_b [log file]

Makes the two links, copies bytes both ways until it is killed, and writes a line each time a program changes a port's
speed or stop bits: what the kernel really got, read back with TCGETS2.
"""
import fcntl, os, pty, select, signal, struct, sys, tty

TCGETS2 = 0x802C542A  # struct termios2: 4 x u32 flags, line + 19 control characters, 2 x u32 speeds
CSTOPB = 0o100
BOTHER = 0o010000
CBAUD = 0o010017


def settings(fd):
    f = struct.unpack("=4I20B2I", fcntl.ioctl(fd, TCGETS2, bytes(44)))
    return "baud=%d stop=%d%s" % (f[-1], 2 if f[2] & CSTOPB else 1, " (BOTHER)" if f[2] & CBAUD == BOTHER else "")


def main():
    links = sys.argv[1:3]
    log = open(sys.argv[3], "w", buffering=1) if len(sys.argv) > 3 else sys.stdout
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(0))
    ends = []
    for link in links:
        master, slave = pty.openpty()
        tty.setraw(slave)
        if os.path.islink(link):
            os.unlink(link)
        os.symlink(os.ttyname(slave), link)
        ends.append((master, slave))
    last = [settings(s) for _, s in ends]
    count = [0, 0]
    try:
        print("ready", *(os.readlink(x) for x in links), file=log, flush=True)
        while True:
            ready, _, _ = select.select([m for m, _ in ends], [], [], 0.02)
            for i, (master, _) in enumerate(ends):
                if master in ready:
                    data = os.read(master, 65536)
                    count[i] += len(data)
                    os.write(ends[1 - i][0], data)
            for i, (_, slave) in enumerate(ends):
                now = settings(slave)
                if now != last[i]:
                    print(links[i], now, file=log, flush=True)
                    last[i] = now
    finally:
        print("bytes sent by each end:", *count, file=log, flush=True)
        for link in links:
            os.unlink(link)


main()
