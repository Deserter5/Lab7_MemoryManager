#include "memory_info.h"
#include <iostream>
#include <iomanip>
#include <sstream>

std::string formatAddress(LPCVOID address)
{
    std::ostringstream oss;
    oss << "0x" << std::hex << std::uppercase
        << std::setw(static_cast<int>(sizeof(void*) * 2))
        << std::setfill('0') << reinterpret_cast<ULONG_PTR>(address);
    return oss.str();
}

std::string formatHex(SIZE_T value)
{
    std::ostringstream oss;
    oss << "0x" << std::hex << std::uppercase << value;
    return oss.str();
}

std::string stateToString(DWORD state)
{
    switch (state)
    {
    case MEM_COMMIT:
        return "MEM_COMMIT";
    case MEM_RESERVE:
        return "MEM_RESERVE";
    case MEM_FREE:
        return "MEM_FREE";
    default:
        return "UNKNOWN";
    }
}

std::string typeToString(DWORD type)
{
    switch (type)
    {
    case MEM_PRIVATE:
        return "MEM_PRIVATE";
    case MEM_MAPPED:
        return "MEM_MAPPED";
    case MEM_IMAGE:
        return "MEM_IMAGE";
    default:
        return "UNKNOWN";
    }
}

std::string protectToString(DWORD protect)
{
    if (protect == 0)
    {
        return "NONE";
    }

    std::string result;
    DWORD baseProtect = protect & 0xFF;

    switch (baseProtect)
    {
    case PAGE_NOACCESS:
        result = "PAGE_NOACCESS";
        break;
    case PAGE_READONLY:
        result = "PAGE_READONLY";
        break;
    case PAGE_READWRITE:
        result = "PAGE_READWRITE";
        break;
    case PAGE_WRITECOPY:
        result = "PAGE_WRITECOPY";
        break;
    case PAGE_EXECUTE:
        result = "PAGE_EXECUTE";
        break;
    case PAGE_EXECUTE_READ:
        result = "PAGE_EXECUTE_READ";
        break;
    case PAGE_EXECUTE_READWRITE:
        result = "PAGE_EXECUTE_READWRITE";
        break;
    case PAGE_EXECUTE_WRITECOPY:
        result = "PAGE_EXECUTE_WRITECOPY";
        break;
    default:
        result = "UNKNOWN";
        break;
    }

    if (protect & PAGE_GUARD)
    {
        result += " | PAGE_GUARD";
    }
    if (protect & PAGE_NOCACHE)
    {
        result += " | PAGE_NOCACHE";
    }
    if (protect & PAGE_WRITECOMBINE)
    {
        result += " | PAGE_WRITECOMBINE";
    }

    return result;
}

void printSystemInfo()
{
    SYSTEM_INFO si;
    GetSystemInfo(&si);

    std::cout << "\nSystem Information (GetSystemInfo)\n";
    std::cout << "Page Size:                  " << si.dwPageSize << " bytes\n";
    std::cout << "Allocation Granularity:     " << si.dwAllocationGranularity << " bytes\n";
    std::cout << "Number of Processors:       " << si.dwNumberOfProcessors << "\n";
    std::cout << "Minimum Application Addr:   " << formatAddress(si.lpMinimumApplicationAddress) << "\n";
    std::cout << "Maximum Application Addr:   " << formatAddress(si.lpMaximumApplicationAddress) << "\n";

    MEMORYSTATUSEX memStatus;
    memStatus.dwLength = sizeof(memStatus);

    if (GlobalMemoryStatusEx(&memStatus))
    {
        const double toMB = 1024.0 * 1024.0;
        std::cout << "\nMemory Status (GlobalMemoryStatusEx)\n";
        std::cout << std::fixed << std::setprecision(2);
        std::cout << "Memory Load:                " << memStatus.dwMemoryLoad << " %\n";
        std::cout << "Total Physical Memory:      " << memStatus.ullTotalPhys << " bytes ("
            << (memStatus.ullTotalPhys / toMB) << " MB)\n";
        std::cout << "Available Physical Memory:  " << memStatus.ullAvailPhys << " bytes ("
            << (memStatus.ullAvailPhys / toMB) << " MB)\n";
        std::cout << "Total Page File:            " << memStatus.ullTotalPageFile << " bytes ("
            << (memStatus.ullTotalPageFile / toMB) << " MB)\n";
        std::cout << "Available Page File:        " << memStatus.ullAvailPageFile << " bytes ("
            << (memStatus.ullAvailPageFile / toMB) << " MB)\n";
        std::cout << "Total Virtual Memory:       " << memStatus.ullTotalVirtual << " bytes ("
            << (memStatus.ullTotalVirtual / toMB) << " MB)\n";
        std::cout << "Available Virtual Memory:   " << memStatus.ullAvailVirtual << " bytes ("
            << (memStatus.ullAvailVirtual / toMB) << " MB)\n";
    }
    else
    {
        std::cout << "GlobalMemoryStatusEx failed. Error: " << GetLastError() << "\n";
    }
}

void scanVirtualAddressSpace()
{
    SYSTEM_INFO si;
    GetSystemInfo(&si);

    LPCVOID address = si.lpMinimumApplicationAddress;
    MEMORY_BASIC_INFORMATION mbi;
    SIZE_T regionCount = 0;

    std::cout << "\nVirtual Address Space Regions\n";
    std::cout << std::left
        << std::setw(20) << "Base Address"
        << std::setw(18) << "Region Size"
        << std::setw(14) << "Type"
        << std::setw(14) << "State"
        << "Protect\n";
    std::cout << std::string(85, '-') << "\n";

    while (reinterpret_cast<ULONG_PTR>(address) <= reinterpret_cast<ULONG_PTR>(si.lpMaximumApplicationAddress))
    {
        if (VirtualQuery(address, &mbi, sizeof(mbi)) != sizeof(mbi))
        {
            break;
        }

        std::cout << std::left
            << std::setw(20) << formatAddress(mbi.BaseAddress)
            << std::setw(18) << formatHex(mbi.RegionSize)
            << std::setw(14) << typeToString(mbi.Type)
            << std::setw(14) << stateToString(mbi.State)
            << protectToString(mbi.Protect) << "\n";

        regionCount++;

        ULONG_PTR nextAddress = reinterpret_cast<ULONG_PTR>(mbi.BaseAddress) + mbi.RegionSize;
        if (nextAddress <= reinterpret_cast<ULONG_PTR>(address))
        {
            break;
        }

        address = reinterpret_cast<LPCVOID>(nextAddress);
    }

    std::cout << std::string(85, '-') << "\n";
    std::cout << "Total regions scanned: " << regionCount << "\n";
}

void allocateMemoryTwoStage()
{
    SYSTEM_INFO si;
    GetSystemInfo(&si);

    SIZE_T requestedSize = 0;
    std::cout << "\nEnter desired region size in bytes: ";
    if (!(std::cin >> requestedSize) || requestedSize == 0)
    {
        std::cout << "Invalid size entered.\n";
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        return;
    }

    LPVOID reservedAddress = VirtualAlloc(nullptr, requestedSize, MEM_RESERVE, PAGE_READWRITE);
    if (reservedAddress == nullptr)
    {
        std::cout << "Reservation (MEM_RESERVE) failed. Error: " << GetLastError() << "\n";
        return;
    }

    std::cout << "Stage 1 (MEM_RESERVE) succeeded.\n";
    std::cout << "Reserved Base Address: " << formatAddress(reservedAddress) << "\n";

    SIZE_T commitSize = (requestedSize < si.dwPageSize) ? requestedSize : si.dwPageSize;
    LPVOID committedAddress = VirtualAlloc(reservedAddress, commitSize, MEM_COMMIT, PAGE_READWRITE);

    if (committedAddress == nullptr)
    {
        std::cout << "Commit (MEM_COMMIT) failed. Error: " << GetLastError() << "\n";
        VirtualFree(reservedAddress, 0, MEM_RELEASE);
        return;
    }

    std::cout << "Stage 2 (MEM_COMMIT) succeeded.\n";
    std::cout << "Committed Address:     " << formatAddress(committedAddress) << "\n";
    std::cout << "Committed Size:        " << commitSize << " bytes\n";
}

void changeMemoryProtection()
{
    std::string addrInput;
    std::cout << "\nEnter page base address in hex (e.g. 0x000001A2B3C40000): ";
    std::cin >> addrInput;

    ULONG_PTR rawAddress = 0;
    try
    {
        size_t processed = 0;
        rawAddress = std::stoull(addrInput, &processed, 16);
        if (processed != addrInput.length())
        {
            std::cout << "Invalid hexadecimal address format.\n";
            return;
        }
    }
    catch (...)
    {
        std::cout << "Failed to parse address.\n";
        return;
    }

    std::cout << "Select new protection:\n";
    std::cout << "1. PAGE_READONLY\n";
    std::cout << "2. PAGE_READWRITE\n";
    std::cout << "3. PAGE_NOACCESS\n";
    std::cout << "Choice: ";

    int choice = 0;
    if (!(std::cin >> choice))
    {
        std::cout << "Invalid choice.\n";
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        return;
    }

    DWORD newProtect = 0;
    switch (choice)
    {
    case 1:
        newProtect = PAGE_READONLY;
        break;
    case 2:
        newProtect = PAGE_READWRITE;
        break;
    case 3:
        newProtect = PAGE_NOACCESS;
        break;
    default:
        std::cout << "Unknown protection option.\n";
        return;
    }

    SYSTEM_INFO si;
    GetSystemInfo(&si);

    LPVOID targetAddress = reinterpret_cast<LPVOID>(rawAddress);
    DWORD oldProtect = 0;

    if (!VirtualProtect(targetAddress, si.dwPageSize, newProtect, &oldProtect))
    {
        std::cout << "VirtualProtect failed. Error: " << GetLastError() << "\n";
        return;
    }

    std::cout << "VirtualProtect succeeded.\n";
    std::cout << "Old Protection: " << protectToString(oldProtect) << "\n";
    std::cout << "New Protection: " << protectToString(newProtect) << "\n";

    MEMORY_BASIC_INFORMATION mbi;
    if (VirtualQuery(targetAddress, &mbi, sizeof(mbi)) == sizeof(mbi))
    {
        std::cout << "\nVerification (VirtualQuery)\n";
        std::cout << "Base Address: " << formatAddress(mbi.BaseAddress) << "\n";
        std::cout << "Region Size:  " << formatHex(mbi.RegionSize) << "\n";
        std::cout << "State:        " << stateToString(mbi.State) << "\n";
        std::cout << "Type:         " << typeToString(mbi.Type) << "\n";
        std::cout << "Protect:      " << protectToString(mbi.Protect) << "\n";
    }
    else
    {
        std::cout << "VirtualQuery verification failed. Error: " << GetLastError() << "\n";
    }
}