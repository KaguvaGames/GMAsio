// Windows: serial port list from SetupAPI (names from HARDWARE\DEVICEMAP\SERIALCOMM, details from the device tree).
#ifdef _WIN32
#include "asio_engine.h"

#include <windows.h>
#include <initguid.h>
#include <devpkey.h>
#include <setupapi.h>
#include <cfgmgr32.h>

#include <algorithm>
#include <cwctype>

namespace ax
{
    void append_virtual_ports(std::vector<gm_structs::AsioSerialPortInfo>& out);

    namespace
    {
        std::string utf8(const std::wstring& w)
        {
            if (w.empty()) return {};
            int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
            std::string s((size_t)n, '\0');
            WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), s.data(), n, nullptr, nullptr);
            return s;
        }

        std::wstring reg_prop(HDEVINFO set, SP_DEVINFO_DATA& d, DWORD prop)
        {
            wchar_t buf[1024];
            DWORD type = 0, size = 0;
            if (!SetupDiGetDeviceRegistryPropertyW(set, &d, prop, &type, (PBYTE)buf, sizeof(buf) - sizeof(wchar_t), &size)) return {};
            buf[size / sizeof(wchar_t)] = 0;
            return buf; // first string of a multi-sz
        }

        std::wstring dev_prop(HDEVINFO set, SP_DEVINFO_DATA& d, const DEVPROPKEY& key)
        {
            wchar_t buf[1024];
            DEVPROPTYPE type = 0;
            DWORD size = 0;
            if (!SetupDiGetDevicePropertyW(set, &d, &key, &type, (PBYTE)buf, sizeof(buf) - sizeof(wchar_t), &size, 0)) return {};
            if (type != DEVPROP_TYPE_STRING) return {};
            buf[size / sizeof(wchar_t)] = 0;
            return buf;
        }

        std::wstring instance_id(DEVINST inst)
        {
            wchar_t buf[MAX_DEVICE_ID_LEN + 1] = {};
            if (CM_Get_Device_IDW(inst, buf, MAX_DEVICE_ID_LEN, 0) != CR_SUCCESS) return {};
            return buf;
        }

        std::wstring upper(std::wstring s)
        {
            for (auto& c : s) c = (wchar_t)std::towupper(c);
            return s;
        }

        int hex_after(const std::wstring& s, const wchar_t* tag)
        {
            auto p = s.find(tag);
            if (p == std::wstring::npos) return 0;
            p += wcslen(tag);
            return (int)wcstol(s.substr(p, 4).c_str(), nullptr, 16);
        }

        // "USB\VID_2341&PID_0043\85036313130351F0B0A1" -> the serial (not when Windows made the id up: it has '&')
        std::string usb_serial(const std::wstring& inst)
        {
            auto p = inst.rfind(L'\\');
            if (p == std::wstring::npos) return {};
            std::wstring last = inst.substr(p + 1);
            if (last.find(L'&') != std::wstring::npos) return {};
            return utf8(last);
        }
    }

    std::vector<std::string> serial_enumerate_names()
    {
        std::vector<std::string> out;
        HKEY key;
        if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"HARDWARE\\DEVICEMAP\\SERIALCOMM", 0, KEY_READ, &key) != ERROR_SUCCESS) return out;
        for (DWORD i = 0;; ++i)
        {
            wchar_t name[256], data[256];
            DWORD nlen = 256, dlen = sizeof(data) - sizeof(wchar_t), type = 0;
            LONG r = RegEnumValueW(key, i, name, &nlen, nullptr, &type, (LPBYTE)data, &dlen);
            if (r == ERROR_NO_MORE_ITEMS) break;
            if (r != ERROR_SUCCESS || type != REG_SZ) continue;
            data[dlen / sizeof(wchar_t)] = 0;
            out.push_back(utf8(data));
        }
        RegCloseKey(key);
        std::sort(out.begin(), out.end());
        return out;
    }

    std::vector<gm_structs::AsioSerialPortInfo> serial_enumerate()
    {
        std::vector<gm_structs::AsioSerialPortInfo> out;
        std::vector<std::string> names = serial_enumerate_names();

        // Every present device that has a PortName (Ports class, modems, com0com's CNCPorts...)
        HDEVINFO set = SetupDiGetClassDevsW(nullptr, nullptr, nullptr, DIGCF_ALLCLASSES | DIGCF_PRESENT);
        if (set != INVALID_HANDLE_VALUE)
        {
            SP_DEVINFO_DATA d{};
            d.cbSize = sizeof(d);
            for (DWORD i = 0; SetupDiEnumDeviceInfo(set, i, &d); ++i)
            {
                HKEY k = SetupDiOpenDevRegKey(set, &d, DICS_FLAG_GLOBAL, 0, DIREG_DEV, KEY_READ);
                if (k == INVALID_HANDLE_VALUE) continue;
                wchar_t pn[64] = {};
                DWORD sz = sizeof(pn) - sizeof(wchar_t), type = 0;
                LONG r = RegQueryValueExW(k, L"PortName", nullptr, &type, (LPBYTE)pn, &sz);
                RegCloseKey(k);
                if (r != ERROR_SUCCESS || type != REG_SZ) continue;
                std::string port = utf8(pn);
                if (port.rfind("COM", 0) != 0 && port.rfind("CNC", 0) != 0) continue;
                if (std::find(names.begin(), names.end(), port) == names.end()) continue; // not an active port

                gm_structs::AsioSerialPortInfo p{};
                p.name = port;
                std::wstring friendly = reg_prop(set, d, SPDRP_FRIENDLYNAME);
                std::wstring hwid = reg_prop(set, d, SPDRP_HARDWAREID);
                std::wstring inst = instance_id(d.DevInst);
                p.description = utf8(friendly.empty() ? reg_prop(set, d, SPDRP_DEVICEDESC) : friendly);
                p.manufacturer = utf8(reg_prop(set, d, SPDRP_MFG));
                p.hardware_id = utf8(hwid.empty() ? inst : hwid);
                const std::wstring H = upper(hwid + L" " + inst);
                p.vid = hex_after(H, L"VID_");
                p.pid = hex_after(H, L"PID_");
                if (!p.vid) { p.vid = hex_after(H, L"VID&"); } // Bluetooth LE style ids
                if (H.rfind(L"USB", 0) == 0 || H.find(L"FTDIBUS") != std::wstring::npos || p.vid)
                {
                    p.type = gm_enums::AsioPortType::Usb;
                    p.product = utf8(dev_prop(set, d, DEVPKEY_Device_BusReportedDeviceDesc));
                    // Serial number: on this device's id, or its parent's (composite devices: ...&MI_00)
                    p.serial_number = usb_serial(inst);
                    DEVINST parent;
                    if (p.serial_number.empty() && CM_Get_Parent(&parent, d.DevInst, 0) == CR_SUCCESS)
                    {
                        std::wstring pi = upper(instance_id(parent));
                        if (pi.rfind(L"USB\\", 0) == 0) p.serial_number = usb_serial(pi);
                    }
                    if (H.find(L"FTDIBUS") != std::wstring::npos && p.serial_number.empty())
                    {
                        // FTDIBUS\VID_0403+PID_6001+A50285BIA\0000
                        auto a = H.find(L"PID_");
                        auto plus = a == std::wstring::npos ? a : H.find(L'+', a);
                        auto end = plus == std::wstring::npos ? plus : H.find(L'\\', plus);
                        if (plus != std::wstring::npos && end != std::wstring::npos) p.serial_number = utf8(inst.substr(plus + 1, end - plus - 1));
                    }
                    if (p.product.empty()) p.product = p.description;
                }
                else if (H.find(L"BTHENUM") != std::wstring::npos || H.find(L"BTHLE") != std::wstring::npos)
                    p.type = gm_enums::AsioPortType::Bluetooth;
                else if (H.find(L"COM0COM") != std::wstring::npos || H.find(L"VIRTUAL") != std::wstring::npos)
                    p.type = gm_enums::AsioPortType::Virtual;
                else if (H.find(L"ACPI") != std::wstring::npos || H.find(L"PNP0501") != std::wstring::npos || H.find(L"PCI") != std::wstring::npos)
                    p.type = gm_enums::AsioPortType::Native;
                else
                    p.type = gm_enums::AsioPortType::Unknown;
                out.push_back(std::move(p));
            }
            SetupDiDestroyDeviceInfoList(set);
        }
        // Ports in SERIALCOMM without a device node (some virtual drivers)
        for (auto& n : names)
        {
            bool found = false;
            for (auto& p : out) if (p.name == n) { found = true; break; }
            if (found) continue;
            gm_structs::AsioSerialPortInfo p{};
            p.name = n;
            p.description = n;
            p.type = gm_enums::AsioPortType::Unknown;
            out.push_back(std::move(p));
        }
        std::sort(out.begin(), out.end(), [](auto& a, auto& b) { return a.name < b.name; });
        append_virtual_ports(out);
        return out;
    }
}
#endif
