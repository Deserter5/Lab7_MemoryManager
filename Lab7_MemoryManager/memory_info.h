#pragma once

#include <windows.h>
#include <string>

void printSystemInfo();
void scanVirtualAddressSpace();
void allocateMemoryTwoStage();
void changeMemoryProtection();

std::string formatAddress(LPCVOID address);
std::string formatHex(SIZE_T value);
std::string stateToString(DWORD state);
std::string typeToString(DWORD type);
std::string protectToString(DWORD protect);