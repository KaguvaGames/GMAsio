// macOS: serial port list from IOKit (IOSerialBSDClient services; USB details from the parent USB device).
#if defined(__APPLE__)
#include "asio_engine.h"

#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOKitLib.h>
#include <IOKit/serial/IOSerialKeys.h>

#include <algorithm>

namespace ax
{
    void append_virtual_ports(std::vector<gm_structs::AsioSerialPortInfo>& out);

    namespace
    {
        std::string cfstr(CFTypeRef v)
        {
            if (!v || CFGetTypeID(v) != CFStringGetTypeID()) return {};
            char buf[1024];
            if (CFStringGetCString((CFStringRef)v, buf, sizeof(buf), kCFStringEncodingUTF8)) return buf;
            return {};
        }

        int cfint(CFTypeRef v)
        {
            if (!v || CFGetTypeID(v) != CFNumberGetTypeID()) return 0;
            int n = 0;
            CFNumberGetValue((CFNumberRef)v, kCFNumberIntType, &n);
            return n;
        }

        CFTypeRef search_up(io_object_t s, const char* key)
        {
            CFStringRef k = CFStringCreateWithCString(kCFAllocatorDefault, key, kCFStringEncodingUTF8);
            CFTypeRef v = IORegistryEntrySearchCFProperty(s, kIOServicePlane, k, kCFAllocatorDefault,
                                                          kIORegistryIterateRecursively | kIORegistryIterateParents);
            CFRelease(k);
            return v;
        }

        std::string str_up(io_object_t s, const char* key)
        {
            CFTypeRef v = search_up(s, key);
            std::string r = cfstr(v);
            if (v) CFRelease(v);
            return r;
        }

        int int_up(io_object_t s, const char* key)
        {
            CFTypeRef v = search_up(s, key);
            int r = cfint(v);
            if (v) CFRelease(v);
            return r;
        }

        template<class Fn>
        void for_each_port(Fn&& fn)
        {
            CFMutableDictionaryRef match = IOServiceMatching(kIOSerialBSDServiceValue);
            if (!match) return;
            CFDictionarySetValue(match, CFSTR(kIOSerialBSDTypeKey), CFSTR(kIOSerialBSDAllTypes));
            io_iterator_t it = 0;
            if (IOServiceGetMatchingServices(0 /* default main port */, match, &it) != KERN_SUCCESS) return;
            io_object_t s;
            while ((s = IOIteratorNext(it)))
            {
                CFTypeRef p = IORegistryEntryCreateCFProperty(s, CFSTR(kIOCalloutDeviceKey), kCFAllocatorDefault, 0);
                std::string path = cfstr(p);
                if (p) CFRelease(p);
                if (!path.empty()) fn(s, path);
                IOObjectRelease(s);
            }
            IOObjectRelease(it);
        }
    }

    std::vector<std::string> serial_enumerate_names()
    {
        std::vector<std::string> out;
        for_each_port([&](io_object_t, const std::string& path) { out.push_back(path); });
        std::sort(out.begin(), out.end());
        return out;
    }

    std::vector<gm_structs::AsioSerialPortInfo> serial_enumerate()
    {
        std::vector<gm_structs::AsioSerialPortInfo> out;
        for_each_port([&](io_object_t s, const std::string& path)
        {
            gm_structs::AsioSerialPortInfo p{};
            p.name = path;
            p.vid = int_up(s, "idVendor");
            p.pid = int_up(s, "idProduct");
            if (p.vid)
            {
                p.type = gm_enums::AsioPortType::Usb;
                p.serial_number = str_up(s, "USB Serial Number");
                p.manufacturer = str_up(s, "USB Vendor Name");
                p.product = str_up(s, "USB Product Name");
                if (p.manufacturer.empty()) p.manufacturer = str_up(s, "kUSBVendorString");
                if (p.product.empty()) p.product = str_up(s, "kUSBProductString");
            }
            else if (path.find("Bluetooth") != std::string::npos || !str_up(s, "BTAddress").empty())
                p.type = gm_enums::AsioPortType::Bluetooth;
            else if (path.find("debug-console") != std::string::npos || path.find("wlan-debug") != std::string::npos)
                p.type = gm_enums::AsioPortType::Virtual;
            else
                p.type = gm_enums::AsioPortType::Native;

            std::string base = str_up(s, kIOTTYDeviceKey);
            p.description = !p.product.empty() ? p.product + " (" + path + ")" : (base.empty() ? path : base);
            io_string_t reg = {};
            if (IORegistryEntryGetPath(s, kIOServicePlane, reg) == KERN_SUCCESS) p.hardware_id = reg;
            out.push_back(std::move(p));
        });
        std::sort(out.begin(), out.end(), [](auto& a, auto& b) { return a.name < b.name; });
        append_virtual_ports(out);
        return out;
    }
}
#endif
