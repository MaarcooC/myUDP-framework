#include "UdpNode.h"
#include "Protocol.h"
#include <iostream>
#include <cstring>
#include <unistd.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <cerrno>

UdpNode::UdpNode() : sock_fd_(-1), is_initialized_(false) {}

UdpNode::~UdpNode() {closeSocket();}

// initialize UDP socket
bool UdpNode::init(uint16_t local_port) {
    // creates udp socket
    sock_fd_ = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock_fd_ < 0) {
        std::cerr << "[UdpNode] Failed to create socket: " << strerror(errno) << "\n";
        return false;
    }

    // set socket to NON-BLOCKING mode (for real time loops)
    int flags = fcntl(sock_fd_, F_GETFL, 0);
    if (flags < 0 || fcntl(sock_fd_, F_SETFL, flags | O_NONBLOCK) < 0) {
        std::cerr << "[UdpNode] Failed to set O_NONBLOCK: " << strerror(errno) << "\n";
        closeSocket();
        return false;
    }

    // bind socket to specified local port
    sockaddr_in local_addr{};
    local_addr.sin_family = AF_INET;
    local_addr.sin_addr.s_addr = INADDR_ANY; // Listen on all local interfaces
    local_addr.sin_port = htons(local_port); // Host-to-network byte order

    if (bind(sock_fd_, reinterpret_cast<sockaddr*>(&local_addr), sizeof(local_addr)) < 0) {
        std::cerr << "[UdpNode] Failed to bind to port " << local_port << ": " << strerror(errno) << "\n";
        closeSocket();
        return false;
    }

    is_initialized_ = true;
    return true;
}

// sends packet
bool UdpNode::sendPacket(const std::string& target_ip, uint16_t target_port, const void* data, size_t size) {
    if (!is_initialized_) return false;

    sockaddr_in target_addr{};
    target_addr.sin_family = AF_INET;
    target_addr.sin_port = htons(target_port);

    if (inet_pton(AF_INET, target_ip.c_str(), &target_addr.sin_addr) <= 0) {
        std::cerr << "[UdpNode] Invalid target IP address\n";
        return false;
    }

    ssize_t sent_bytes = sendto(
        sock_fd_,
        data,
        size,
        0,
        reinterpret_cast<sockaddr*>(&target_addr),
        sizeof(target_addr)
    );

    return sent_bytes == static_cast<ssize_t>(size);
}

// receive packet
int UdpNode::receivePacket(void* buffer, size_t max_size) {
    if (!is_initialized_) return -1;

    sockaddr_in sender_addr{};
    socklen_t addr_len = sizeof(sender_addr);

    ssize_t bytes_read = recvfrom(
        sock_fd_,
        buffer,
        max_size,
        0,
        reinterpret_cast<sockaddr*>(&sender_addr),
        &addr_len
    );

    if (bytes_read < 0) {
        // EWOULDBLOCK / EAGAIN means the mailbox is simply empty (normal in non-blocking mode)
        if (errno == EWOULDBLOCK || errno == EAGAIN) {
            return 0;
        }
        std::cerr << "[UdpNode] recvfrom error: " << strerror(errno) << "\n";
        return -1;
    }

    // Basic validation: check minimum size and Magic Number
    if (static_cast<size_t>(bytes_read) < sizeof(PacketHeader)) {
        return 0; // Ignore malformed/short packets
    }

    const auto* header = reinterpret_cast<const PacketHeader*>(buffer);
    if (header->magic_number != NetConfig::MAGIC_NUMBER) {
        return 0; // Ignore packets not belonging to our protocol
    }

    return static_cast<int>(bytes_read);
}

// close socket
void UdpNode::closeSocket() {
    if (sock_fd_ >= 0) {
        close(sock_fd_);
        sock_fd_ = -1;
    }
    is_initialized_ = false;
}