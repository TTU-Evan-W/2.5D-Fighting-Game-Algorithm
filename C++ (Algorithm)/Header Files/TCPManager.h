#pragma once
/**
 * @file      TCPManager.h
 * @author    Evan White
 * @date      11-3-2026
 * @brief     Header file for 'TCPManager.cpp' -> see 'TCPManager.cpp' for more information.
 */


#define ASIO_STANDALONE
#define _WIN32_WINNT 0x0A00 // Target: Windows 10/11

#include <asio-master/include/asio.hpp>

using asio::ip::tcp;

#define PORT 4527 // IJ2P


#pragma pack(push, 1) // Force comipler to not add padding between struct members
struct DataPacket {
    char pad_0000[0x430];
};
#pragma pack(pop) // Restore default packing


class HostTCPManager
{
private:
	DataPacket received_data; // Store the received data in a struct
public:

	// Call when a program is selected or when the program is started.
	HostTCPManager(); 
	
	// Call at our program/algorithm close
	~HostTCPManager();

	// Recieve data from the client
	void receive_data();
};

class ClientTCPManager
{
private:

public:

	// Call when a program is selected or when the program is started.
	ClientTCPManager();

	// Call at our program/algorithm close
	~ClientTCPManager();

	// Recieve data from the client
	void send_data(DataPacket data, const std::string& host_ip);
};