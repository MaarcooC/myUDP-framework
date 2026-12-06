#pragma once
#include <cstdint>
#include <cstddef>
#include <string>

class UdpNode {
public:
    UdpNode();
    ~UdpNode();

    // Prevent copying to avoid double-closing the socket file descriptor
    UdpNode(const UdpNode&) = delete;
    UdpNode& operator=(const UdpNode&) = delete;

    // initializes UDP socket
    bool init(uint16_t local_port);

    // sends raw bytes to a target ip and port
    bool sendPacket(const std::string& target_ip, uint16_t target_port, const void* data, size_t size);

    // Non-blocking receive. Returns number of bytes read (>0) if a valid packet arrived,
    // 0 if the socket buffer is empty, or -1 on error.
    int receivePacket(void* buffer, size_t max_size);

    void closeSocket();

private:
    int sock_fd_;
    bool is_initialized_;
};