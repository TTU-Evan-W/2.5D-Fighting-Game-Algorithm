/**
 * @file      MemUtils.cpp
 * @author    Evan White
 * @date      10-19-2026
 * @brief     Contains the implementation for opening processes, reading memory, and converting pointer chains to addresses. 
 *				This file provides utility functions for interacting with process memory in a Windows environment.
 */
#include "MemUtils.h"

// If we ever decide to write memory (DWORD writeAccess = PROCESS_VM_WRITE + PROCESS_VM_OPERATION;)
#define writeAccess PROCESS_VM_WRITE + PROCESS_VM_OPERATION


#pragma region Pointers Injustice
#define INJ_P2 {0x04346970, 0x108, 0x1420, 0x1498, 0x3F8, 0xD0, 0xB0, 0}
#define INJ_P1_OFF 0x0 // Offset from player 2 base address to player 1 base address
#define INJ_HEALTH_OFF 0x0 // Offset from each player base address to the health value
#define INJ_X_OFF 0x0 // Offset from each player base address to the x position
#define INJ_Y_OFF 0x0 // Offset from each player base address to the y position
#pragma endregion

#pragma region Pointers Mortal Kombat

#pragma endregion



MemUtil::MemUtil(const int pID, const std::string pName)
{
	this->isProcessOpen = true;
	this->isBaseAddressValid = false;
	this->hProcess = OpenProcess(PROCESS_VM_READ, false, pID);
    if (hProcess == NULL)
    {
        // Failed to get a handle
		isProcessOpen = false;
        this->moduleBaseAddress = NULL;
    }
	    
    this->moduleBaseAddress = GetModuleBaseAddress(pID, std::wstring(pName.begin(), pName.end()));

    if (moduleBaseAddress != 0) {
        this->isBaseAddressValid = true;

        std::vector<uintptr_t> player2PointerChain = INJ_P2;
		player2PointerChain[0] += this->moduleBaseAddress; // Add the base address to the first element of the pointer chain
		this->player2Pointer = PointerChainToAddress(player2PointerChain);
    }
}

MemUtil::~MemUtil()
{
    if (this->hProcess != NULL) {
        CloseHandle(this->hProcess); // Stops from leaking memory handles
    }
}

// Helper function to get the base address of a specific module (ex: "Injustice2.exe")
uintptr_t MemUtil::GetModuleBaseAddress(DWORD procId, const std::wstring& modName) {
    uintptr_t modBaseAddr = 0;

    // Take a snapshot of all modules loaded inside the target process
    HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, procId);

    if (hSnap != INVALID_HANDLE_VALUE) {
        MODULEENTRY32W modEntry;
        modEntry.dwSize = sizeof(modEntry);

        // Loop through the modules until we find the one we want
        if (Module32FirstW(hSnap, &modEntry)) {
            do {
                if (modName == modEntry.szModule) {
                    modBaseAddr = (uintptr_t)modEntry.modBaseAddr;
                    break;
                }
            } while (Module32NextW(hSnap, &modEntry));
        }
        CloseHandle(hSnap);
    }
    return modBaseAddr;
}

uintptr_t MemUtil::PointerChainToAddress(std::vector<uintptr_t> intVector)
{
    uintptr_t newAddress = intVector[0];

    for (int i = 0; i < intVector.size();)
    {
        if (i != 0)
        {
            newAddress = newAddress + intVector[i];
            ReadProcessMemory(hProcess, (LPCVOID)newAddress, &newAddress, sizeof(newAddress), nullptr);
            
            if (newAddress == 0)
            {
                return 0;
            }
            
        }

        i++;
    }

    return newAddress;
}

MapPlayers MemUtil::readPlayerDataInjustice()
{
    MapPlayers players = MapPlayers();

    

    return MapPlayers();
}