"""Two emulated USB serial devices (CDC-ACM) joined by a null-modem cable, for testing without hardware.

    sudo modprobe vhci_hcd
    sudo python3 usb_serial_pair.py [log file]          (Ctrl+C / SIGTERM unplugs both)

The kernel's USB/IP host controller (vhci_hcd) gets its USB traffic from this program instead of the network, so the
devices go through the real USB core and the real cdc_acm driver: they show as /dev/ttyACM* with VID 1209, PID A51D /
A51E, maker, product and serial number. Bytes cross over, DTR of one end is DSR + CD of the other. The log has the line
settings, DTR / RTS and breaks each device received. Sending the line "UNPLUG" to the first device pulls it out and
plugs it in again 1.5 seconds later.
"""
import glob, os, select, signal, socket, struct, sys, time

VHCI = "/sys/devices/platform/vhci_hcd.0/"
CMD_SUBMIT, CMD_UNLINK, RET_SUBMIT, RET_UNLINK = 1, 2, 3, 4
EPIPE, ECONNRESET = 32, 104
PARITY = "NOEMS"
STOP = {0: "1", 1: "1.5", 2: "2"}

log = open(sys.argv[1], "w", buffering=1) if len(sys.argv) > 1 else sys.stdout


def say(*a):
    print(*a, file=log, flush=True)


class Device:
    def __init__(self, name, pid):
        self.name, self.pid, self.sock, self.port, self.other = name, pid, None, None, None
        self.reset()

    def reset(self):
        self.bulk_in, self.int_in = [], []          # (seqnum, length) the host is waiting for
        self.tx, self.notes = bytearray(), []       # bytes / notifications waiting for the host
        self.coding, self.lines, self.line_text = bytes([0, 0xC2, 1, 0, 0, 0, 8]), 0, b""

    # --- plugging -----------------------------------------------------------------------------------------------------
    def plug(self):
        self.reset()
        for row in open(VHCI + "status").read().splitlines()[1:]:
            f = row.split()
            if f[0] == "hs" and int(f[2]) == 4:     # VDEV_ST_NULL: a free port
                self.port = int(f[1])
                break
        else:
            sys.exit("no free vhci port")
        self.sock, kernel = socket.socketpair(socket.AF_UNIX, socket.SOCK_STREAM)
        with open(VHCI + "attach", "w") as f:
            f.write("%d %d %d 2" % (self.port, kernel.fileno(), 0x10000 + self.port + 1))  # 2 = full speed
        kernel.close()

    def unplug(self):
        if self.sock is None:
            return
        try:
            with open(VHCI + "detach", "w") as f:
                f.write("%d" % self.port)
        except OSError:
            pass
        self.sock.close()
        self.sock = None

    def tty(self):
        for t in glob.glob("/sys/class/tty/ttyACM*"):
            usb = os.path.realpath(t + "/device/..")
            try:
                if open(usb + "/idVendor").read().strip() == "1209" and int(open(usb + "/idProduct").read(), 16) == self.pid:
                    return "/dev/" + os.path.basename(t)
            except OSError:
                pass
        return None

    # --- USB ----------------------------------------------------------------------------------------------------------
    def recv(self, n):
        b = b""
        while len(b) < n:
            c = self.sock.recv(n - len(b))
            if not c:
                raise ConnectionError
            b += c
        return b

    def reply(self, seq, status, data=b"", length=None):
        self.sock.sendall(struct.pack(">5I", RET_SUBMIT, seq, 0, 0, 0)
                          + struct.pack(">i4I8x", status, len(data) if length is None else length, 0, 0, 0) + data)

    def on_packet(self):
        cmd, seq, _, direction, ep, *_ = struct.unpack(">5I", self.recv(20))
        rest = self.recv(28)
        if cmd == CMD_UNLINK:
            target = struct.unpack(">I", rest[:4])[0]
            found = False
            for q in (self.bulk_in, self.int_in):
                for item in [i for i in q if i[0] == target]:
                    q.remove(item)
                    found = True
            self.sock.sendall(struct.pack(">5Ii24x", RET_UNLINK, seq, 0, 0, 0, -ECONNRESET if found else 0))
            return
        length = struct.unpack(">5I", rest[:20])[1]
        setup = rest[20:]
        out = self.recv(length) if direction == 0 and length else b""
        if ep == 0:
            self.control(seq, setup, out)
        elif direction == 0:                        # bytes from the computer: to the other device's computer side
            self.reply(seq, 0, length=len(out))
            self.line_text = (self.line_text + out)[-64:]
            if self.other.sock and self.other.lines & 1:
                self.other.tx += out
                self.other.pump()
        else:
            (self.bulk_in if ep == 2 else self.int_in).append((seq, length))
            self.pump()

    def pump(self):
        while self.sock and self.tx and self.bulk_in:
            seq, n = self.bulk_in.pop(0)
            self.reply(seq, 0, bytes(self.tx[:n]))
            del self.tx[:n]
        while self.sock and self.notes and self.int_in:
            seq, n = self.int_in.pop(0)
            self.reply(seq, 0, self.notes.pop(0)[:n])

    def serial_state(self, dsr_cd):
        self.notes.append(struct.pack("<BBHHHH", 0xA1, 0x20, 0, 0, 2, 3 if dsr_cd else 0))  # bit 0 DCD, bit 1 DSR
        self.pump()

    def control(self, seq, setup, out):
        kind, req, value, index, length = struct.unpack("<BBHHH", setup)
        answer = None
        if kind == 0x80 and req == 6:
            answer = self.descriptor(value >> 8, value & 255)
        elif (kind, req) == (0x80, 0):
            answer = b"\0\0"
        elif (kind, req) in ((0x00, 9), (0x01, 11), (0x02, 1), (0x00, 5)):
            answer = b""
        elif (kind, req) == (0xA1, 0x21):
            answer = self.coding
        elif (kind, req) == (0x21, 0x20):
            self.coding, answer = out, b""
            baud, stop, parity, bits = struct.unpack("<IBBB", out)
            say(self.name, "line coding: %d baud, %d%s%s" % (baud, bits, PARITY[parity], STOP[stop]))
        elif (kind, req) == (0x21, 0x22):
            self.lines, answer = value, b""
            say(self.name, "DTR=%d RTS=%d" % (value & 1, value >> 1 & 1))
            if self.other.sock:
                self.other.serial_state(value & 1)
        elif (kind, req) == (0x21, 0x23):
            answer = b""
            say(self.name, "break", "on" if value else "off")
        if answer is None:
            self.reply(seq, -EPIPE)
        elif kind & 0x80:
            self.reply(seq, 0, answer[:length])
        else:
            self.reply(seq, 0, length=len(out))

    def descriptor(self, kind, index):
        if kind == 1:
            return struct.pack("<BBHBBBBHHHBBBB", 18, 1, 0x200, 2, 0, 0, 64, 0x1209, self.pid, 0x100, 1, 2, 3, 1)
        if kind == 2:
            # Protocol 0 (not 1 = AT commands), so ModemManager leaves the port alone
            body = (bytes([9, 4, 0, 0, 1, 2, 2, 0, 0]) + bytes([5, 0x24, 0, 0x10, 1]) + bytes([5, 0x24, 1, 0, 1])
                    + bytes([4, 0x24, 2, 6]) + bytes([5, 0x24, 6, 0, 1]) + bytes([7, 5, 0x81, 3, 16, 0, 10])
                    + bytes([9, 4, 1, 0, 2, 10, 0, 0, 0]) + bytes([7, 5, 0x82, 2, 64, 0, 0]) + bytes([7, 5, 0x02, 2, 64, 0, 0]))
            return struct.pack("<BBHBBBBB", 9, 2, 9 + len(body), 2, 1, 0, 0x80, 50) + body
        if kind == 3:
            if index == 0:
                return bytes([4, 3, 9, 4])
            text = ["", "GMAsio test", "Null modem " + self.name, "ASIO-%04X" % self.pid]
            if index < len(text):
                b = text[index].encode("utf-16-le")
                return bytes([len(b) + 2, 3]) + b
        return None


def main():
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(0))
    a, b = Device("A", 0xA51D), Device("B", 0xA51E)
    a.other, b.other = b, a
    ready, replug = False, 0
    try:
        a.plug()
        b.plug()
        while True:
            socks = {d.sock: d for d in (a, b) if d.sock}
            for s in select.select(list(socks), [], [], 0.1)[0]:
                d = socks[s]
                try:
                    if d.sock is s:
                        d.on_packet()
                except (ConnectionError, OSError) as e:
                    say(d.name, "connection lost", e)
                    d.sock = None
            if not ready and a.tty() and b.tty():
                ready = True
                say("ready", a.tty(), b.tty())
            if b"UNPLUG\n" in a.line_text:
                say("A unplugged")
                a.unplug()
                a.line_text = b""
                replug = time.time() + 1.5
            if replug and time.time() > replug:
                replug = 0
                a.plug()
                say("A plugged in again")
    finally:
        a.unplug()
        b.unplug()


main()
