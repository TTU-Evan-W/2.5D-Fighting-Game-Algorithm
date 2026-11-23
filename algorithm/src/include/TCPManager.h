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
#include "gamepad.h"

using asio::ip::tcp;

#define PORT 4527 // IJ2P


#pragma pack(push, 1) // Force comipler to not add padding between struct members
struct DataPacket {
	uint16_t buttons = 0;
	float lx = 0.0f, ly = 0.0f;
	float rx = 0.0f, ry = 0.0f;
	float lt = 0.0f, rt = 0.0f;
};
#pragma pack(pop) // Restore default packing

static_assert(sizeof(DataPacket) == 26, "Packet size must match Python '<Hffffff'");

class HostTCPManager
{
private:
	DataPacket received_data; // Store the received data in a struct

	asio::io_context io;
	tcp::acceptor acc;
	tcp::socket sock;

	DataPacket incoming{};
	DataPacket received_data{};
	std::mutex data_mtx;

	std::thread worker_thread;

	void start_accept();
	void start_read();
public:

	// Call when a program is selected or when the program is started.
	HostTCPManager(); 
	
	// Call at our program/algorithm close
	~HostTCPManager();

	// Recieve data from the client
	DataPacket get_latest_data();

	uint64_t convertDataToBitMask(const DataPacket& pkt, float);
};