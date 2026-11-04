/**
 * @file      TCPManager.cpp
 * @author    Evan White
 * @date      11-3-2026
 * @brief     Contains the implementation for sending data from a client to a host using TCP. 
 *              This file provides utility functions for sending data over a network using the 
 *              TCP protocol in a Windows environment. 
 */
#include "TCPManager.h"



HostTCPManager::HostTCPManager()
{

}

HostTCPManager::~HostTCPManager()
{

}

void HostTCPManager::receive_data()
{
	asio::io_context io;
	tcp::acceptor acceptor(io, tcp::endpoint(tcp::v4(), PORT));

	tcp::socket socket = acceptor.accept();

	DataPacket incoming{};

	asio::read(socket, asio::buffer(&incoming, sizeof(DataPacket)));
}

ClientTCPManager::ClientTCPManager()
{
}

ClientTCPManager::~ClientTCPManager()
{
}

void ClientTCPManager::send_data(DataPacket data, const std::string& host_ip)
{
	asio::io_context io;
	tcp::socket socket(io);

	socket.connect(tcp::endpoint(asio::ip::make_address(host_ip), PORT));

	socket.set_option(tcp::no_delay(true));

	asio::write(socket, asio::buffer(&data, sizeof(DataPacket)));
}
