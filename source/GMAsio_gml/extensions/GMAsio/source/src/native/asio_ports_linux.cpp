// Linux: serial port list from sysfs (/sys/class/tty/*/device); USB details from the USB device above it.
#if defined(__linux__)
#include "asio_engine.h"

#include <dirent.h>
#include <unistd.h>
#include <climits>
#include <cstdlib>

#include <algorithm>
#include <fstream>

namespace ax
{
    void append_virtual_ports(std::vector<gm_structs::AsioSerialPortInfo>& out);

    namespace
    {
        std::string read_line(const std::string& path)
        {
            std::ifstream f(path);
            std::string s;
            if (f) std::getline(f, s);
            while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
            return s;
        }

        bool exists(const std::string& p) { return ::access(p.c_str(), F_OK) == 0; }

        std::string real(const std::string& p)
        {
            char buf[PATH_MAX];
            return ::realpath(p.c_str(), buf) ? std::string(buf) : std::string();
        }

        std::string base(const std::string& p)
        {
            auto i = p.rfind('/');
            return i == std::string::npos ? p : p.substr(i + 1);
        }

        // The kernel makes ttyS0..ttyS31 even when no UART is there: those have type 0 (PORT_UNKNOWN) in sysfs. Reading
        // that file needs no rights and does not touch the port (opening it would raise DTR). Other drivers (USB, ...)
        // have no such file.
        bool is_empty_uart(const std::string& sys) { return read_line(sys + "/type") == "0"; }

        // Driver of the device. Since Linux 6.5 a UART sits under two bus devices whose drivers are just called "port"
        // and "ctrl": the real driver (serial8250, ...) is above them.
        std::string driver_of(std::string dev)
        {
            for (int i = 0; i < 3 && dev.size() > 1; ++i)
            {
                std::string drv = base(real(dev + "/driver"));
                if (drv != "port" && drv != "ctrl") return drv;
                dev = dev.substr(0, dev.rfind('/'));
            }
            return {};
        }

        struct Found
        {
            std::string name, sys, driver;
        };

        std::vector<Found> scan()
        {
            std::vector<Found> out;
            DIR* d = ::opendir("/sys/class/tty");
            if (!d) return out;
            while (dirent* e = ::readdir(d))
            {
                std::string n = e->d_name;
                if (n == "." || n == "..") continue;
                std::string sys = "/sys/class/tty/" + n;
                if (!exists(sys + "/device")) continue; // consoles, ptys, vts
                std::string dev = "/dev/" + n;
                if (!exists(dev)) continue;
                if (is_empty_uart(sys)) continue;
                std::string device = real(sys + "/device");
                out.push_back({dev, device, driver_of(device)});
            }
            ::closedir(d);
            std::sort(out.begin(), out.end(), [](auto& a, auto& b) { return a.name < b.name; });
            return out;
        }

        int hex(const std::string& s) { return s.empty() ? 0 : (int)std::strtol(s.c_str(), nullptr, 16); }
    }

    std::vector<std::string> serial_enumerate_names()
    {
        std::vector<std::string> out;
        for (auto& f : scan()) out.push_back(f.name);
        return out;
    }

    std::vector<gm_structs::AsioSerialPortInfo> serial_enumerate()
    {
        std::vector<gm_structs::AsioSerialPortInfo> out;
        for (auto& f : scan())
        {
            gm_structs::AsioSerialPortInfo p{};
            p.name = f.name;
            p.hardware_id = f.sys;
            // Walk up to the USB device (the folder with idVendor)
            std::string dir = f.sys;
            std::string usb;
            for (int i = 0; i < 6 && dir.size() > 1; ++i)
            {
                if (exists(dir + "/idVendor")) { usb = dir; break; }
                auto k = dir.rfind('/');
                if (k == std::string::npos || k == 0) break;
                dir = dir.substr(0, k);
            }
            if (!usb.empty())
            {
                p.type = gm_enums::AsioPortType::Usb;
                p.vid = hex(read_line(usb + "/idVendor"));
                p.pid = hex(read_line(usb + "/idProduct"));
                p.serial_number = read_line(usb + "/serial");
                p.manufacturer = read_line(usb + "/manufacturer");
                p.product = read_line(usb + "/product");
                p.description = (p.product.empty() ? f.driver : p.product) + " (" + f.name + ")";
            }
            else
            {
                if (f.sys.find("bluetooth") != std::string::npos || f.name.find("rfcomm") != std::string::npos)
                    p.type = gm_enums::AsioPortType::Bluetooth;
                else
                    p.type = gm_enums::AsioPortType::Native;
                p.description = f.driver.empty() ? f.name : f.driver + " (" + f.name + ")";
            }
            out.push_back(std::move(p));
        }
        append_virtual_ports(out);
        return out;
    }
}
#endif
