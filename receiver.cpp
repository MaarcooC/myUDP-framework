#include "include/UdpNode.h"
#include "include/Protocol.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <cstring>

int main() {
    UdpNode node;
    if (!node.init(NetConfig::PORT_NODE_B)) {
        return 1;
    }

    std::cout << "[Node B] Listening on port " << NetConfig::PORT_NODE_B << "\n";

    uint8_t rx_buffer[NetConfig::MAX_PACKET_SIZE];
    
    // State tracking to discard out-of-order or duplicate packets
    uint32_t last_type1_seq = 0;
    uint32_t last_type2_seq = 0;
    Type1Packet latest_pkt1{};

    while (true) {
        // Drain the entire socket queue at the start of every tick
        int bytes = 0;
        while ((bytes = node.receivePacket(rx_buffer, sizeof(rx_buffer))) > 0) {
            const auto* header = reinterpret_cast<const PacketHeader*>(rx_buffer);

            if (header->type == PacketType::TYPE1 && bytes == sizeof(Type1Packet)) {
                // Only accept newer Type1 packets
                if (header->sequence_number > last_type1_seq) {
                    last_type1_seq = header->sequence_number;
                    std::memcpy(&latest_pkt1, rx_buffer, sizeof(Type1Packet));
                }
            } 
            else if (header->type == PacketType::TYPE2 && bytes == sizeof(Type2Packet)) {
                // Process Type2 packet ONLY the first time we see this sequence number
                if (header->sequence_number > last_type2_seq) {
                    last_type2_seq = header->sequence_number;
                    const auto* pkt2 = reinterpret_cast<const Type2Packet*>(rx_buffer);
                    std::cout << "\n>>> [Node B] RECEIVED TYPE2 | X: " << pkt2->x 
                              << " | Y: " << pkt2->y 
                              << " (Seq: " << header->sequence_number << ") <<<\n\n";
                }
                // Duplicates from the 10-tick burst are silently ignored here
            }
        }

        // Proceed with loop logic using the freshest Type1 data available
        if (last_type1_seq > 0) {
            std::cout << "[Node B] Seq: " << last_type1_seq 
                      << " | T: " << latest_pkt1.header.timestamp 
                      << "s | X: " << latest_pkt1.x 
                      << " | Y: " << latest_pkt1.y << "\n";
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    return 0;
}