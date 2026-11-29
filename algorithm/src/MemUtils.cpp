/**
 * @file      MemUtils.cpp
 * @author    Evan White
 * @date      10-19-2026
 * @brief     Contains the implementation for opening processes, reading memory, and converting pointer chains to addresses. 
 *				This file provides utility functions for interacting with process memory in a Windows environment.
 */
#include "include/MemUtils.h"








MemUtil::MemUtil(const int pID, const std::string pName)
{
	this->isProcessOpen = true;
	this->isBaseAddressValid = false;
	this->hProcess = OpenProcess(PROCESS_VM_READ, false, pID);
    if (hProcess == NULL)
    {
        // Failed to get a handle
		isProcessOpen = false;
        this->moduleBaseAddress = 0;
    }
	    
    this->moduleBaseAddress = GetModuleBaseAddress(pID, std::wstring(pName.begin(), pName.end()));

    if (moduleBaseAddress != 0) {
        this->isBaseAddressValid = true;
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

bool MemUtil::readPlayerDataInjustice(IJ2_MapPlayers& gameMap)
{
    if (hProcess == NULL)
    {
        // Invalid function call
        return false;
	}

    if (!isProcessOpen || !isBaseAddressValid)
    {
        // Invalid function call
        return false;
    }

    std::vector<uintptr_t> offsets_gameInfo = IJ2_GAMEINFO;
    offsets_gameInfo[0] += this->moduleBaseAddress;

	uintptr_t GameInfoAddress = PointerChainToAddress(offsets_gameInfo);

    if (!ReadProcessMemory(hProcess, (LPCVOID)GameInfoAddress, &gameMap.gameInfo, sizeof(IJ2_GameInfoData), nullptr))
        return false;

    if (gameMap.gameInfo.p1InfoPtr == 0 || gameMap.gameInfo.p2InfoPtr == 0)
    {
        // Probably not in a game.
        return false;
	}

    if (!ReadProcessMemory(hProcess, (LPCVOID)gameMap.gameInfo.p1InfoPtr, &gameMap.p1Info, sizeof(IJ2_PlayerInfoData), nullptr))
		return false;
    if (!ReadProcessMemory(hProcess, (LPCVOID)gameMap.gameInfo.p2InfoPtr, &gameMap.p2Info, sizeof(IJ2_PlayerInfoData), nullptr))
		return false;

    if (!ReadProcessMemory(hProcess, (LPCVOID)gameMap.p1Info.objPtr, &gameMap.p1, sizeof(IJ2_PlayerEntity), nullptr))
        return false;
    if (!ReadProcessMemory(hProcess, (LPCVOID)gameMap.p2Info.objPtr, &gameMap.p2, sizeof(IJ2_PlayerEntity), nullptr))
		return false;


    uintptr_t p1SpecialMovePTR = 0;
    uintptr_t p2SpecialMovePTR = 0;
    char p1SM[64] = "";
    char p2SM[64] = "";

    if (ReadProcessMemory(hProcess, (LPCVOID)gameMap.p1.special_move_script, &p1SpecialMovePTR, sizeof(p1SpecialMovePTR), nullptr))
    {
        if (p1SpecialMovePTR == 0)
            gameMap.p1SpecialMoveName = "";
        else if (!ReadProcessMemory(hProcess, (LPCVOID)p1SpecialMovePTR, &p1SM, sizeof(char[64]), nullptr))
            gameMap.p1SpecialMoveName = "";
    }
    else
        gameMap.p1SpecialMoveName = "";

    if (ReadProcessMemory(hProcess, (LPCVOID)gameMap.p2.special_move_script, &p2SpecialMovePTR, sizeof(p2SpecialMovePTR), nullptr))
    {
        if (p2SpecialMovePTR == 0)
            gameMap.p2SpecialMoveName = "";
        else if (!ReadProcessMemory(hProcess, (LPCVOID)p2SpecialMovePTR, &p2SM, sizeof(char[64]), nullptr))
            gameMap.p2SpecialMoveName = "";
    }
    else
        gameMap.p2SpecialMoveName = "";
    
    if (p1SM != "")
        gameMap.p1SpecialMoveName = p1SM;

    if (p2SM != "")
        gameMap.p2SpecialMoveName = p2SM;

    return true;
}
