/**
 * @file      TCPManager.cpp
 * @author    Evan White
 * @date      11-3-2026
 * @brief     Contains the implementation for sending data from a client to a host using TCP. 
 *              This file provides utility functions for sending data over a network using the 
 *              TCP protocol in a Windows environment. 
 */
#include "include/TCPManager.h"

   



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

uint64_t HostTCPManager::convertDataToBitMask(const DataPacket& pkt, float triggerThreshold = 0.5f)
{
	uint64_t mask = InputMask::NONE;
	const uint16_t b = pkt.buttons;

	// --- Face Buttons ---
	if (b & 0x1000) mask |= InputMask::m_CROSS;      // A
	if (b & 0x2000) mask |= InputMask::m_CIRCLE;     // B
	if (b & 0x4000) mask |= InputMask::m_TRIANGLE;   // Y
	if (b & 0x8000) mask |= InputMask::m_SQUARE;     // X

	// --- Shoulders, Thumbs, Menu ---
	if (b & 0x0100) mask |= InputMask::m_SHOULDER_L; // LB
	if (b & 0x0200) mask |= InputMask::m_SHOULDER_R; // RB
	if (b & 0x0040) mask |= InputMask::m_THUMB_L;    // LS
	if (b & 0x0080) mask |= InputMask::m_THUMB_R;    // RS
	if (b & 0x0020) mask |= InputMask::m_OPTIONS;    // Start
	if (b & 0x0010) mask |= InputMask::m_SHARE;      // Back

	// --- Analog Triggers (Float -> Digital Bit) ---
	if (pkt.lt > triggerThreshold) mask |= InputMask::m_TRIGGER_L;
	if (pkt.rt > triggerThreshold) mask |= InputMask::m_TRIGGER_R;

	// --- D-Pad (Diagonals combine automatically) ---
	if (b & 0x0001) mask |= InputMask::m_DPAD_UP;
	if (b & 0x0002) mask |= InputMask::m_DPAD_DOWN;
	if (b & 0x0004) mask |= InputMask::m_DPAD_LEFT;
	if (b & 0x0008) mask |= InputMask::m_DPAD_RIGHT;

	return mask;
}