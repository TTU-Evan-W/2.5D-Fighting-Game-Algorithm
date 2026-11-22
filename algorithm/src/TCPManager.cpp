/**
 * @file      TCPManager.cpp
 * @author    Evan White
 * @date      11-3-2026
 * @brief     Contains the implementation for sending data from a client to a host using TCP. 
 *              This file provides utility functions for sending data over a network using the 
 *              TCP protocol in a Windows environment. 
 */
#include "TCPManager.h"

   



HostTCPManager::HostTCPManager() :
	acc(io, tcp::endpoint(tcp::v4(), PORT)), 
	sock(io)
{
	start_accept();

	// Background thread for async events
	worker_thread = std::thread([this]() {
		io.run();
	});
}

HostTCPManager::~HostTCPManager()
{
	io.stop();

	if (worker_thread.joinable()) {
		worker_thread.join();
	}
}


void HostTCPManager::start_accept()
{
	acc.async_accept(sock, [this](const asio::error_code& ec) {
		if (!ec) {
			// Lowest latency
			asio::error_code opt_ec;
			sock.set_option(tcp::no_delay(true), opt_ec);
			
			start_read();
		}
		else if (ec != asio::error::operation_aborted) {
			start_accept();
		}
	});
}

void HostTCPManager::start_read()
{
	asio::async_read(sock, asio::buffer(&incoming, sizeof(DataPacket)),
		[this](const asio::error_code& ec, std::size_t) {
			if (!ec) {
				{
					std::lock_guard<std::mutex> lock(data_mtx);
					received_data = incoming;
				}

				// Queue the next read:
				start_read();
			}
			else {
				// Client disconnected: close socket and wait for reconnect...
				asio::error_code close_ec;
				sock.close(close_ec);

				if (ec != asio::error::operation_aborted) {
					start_accept();
				}
			}
		});
}

DataPacket HostTCPManager::get_latest_data()
{
	std::lock_guard<std::mutex> lock(data_mtx);
	return received_data;
}