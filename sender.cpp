#include "include/UdpNode.h"
#include "include/Protocol.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <cmath>

int main() {
    UdpNode node;
    if (!node.init(NetConfig::PORT_NODE_A)) {
        return 1;
    }

    std::cout << "[Node A] Started on port " << NetConfig::PORT_NODE_A << "\n";

    uint32_t type1_seq = 0;
    uint32_t type2_seq = 0;
    double sim_time = 0.0;
    const double dt = 0.1; // 10 Hz loop for readable console output

    // Burst state variables for Type2Packet
    int type2_burst_remaining = 0;
    Type2Packet active_pkt2{};

    int tick = 0;
    while (true) {
        sim_time += dt;
        tick++;

        // Send continuous Type1Packet every tick
        Type1Packet pkt1{};
        pkt1.header.magic_number = NetConfig::MAGIC_NUMBER;
        pkt1.header.type = PacketType::TYPE1;
        pkt1.header.sender = SenderId::NODE_A;
        pkt1.header.sequence_number = ++type1_seq;
        pkt1.header.timestamp = sim_time;
        pkt1.x = tick;
        pkt1.y = tick * 10;

        node.sendPacket(NetConfig::LOCALHOST, NetConfig::PORT_NODE_B, &pkt1, sizeof(pkt1));

        // Trigger a discrete Type2Packet event at tick 30
        if (tick == 30) {
            std::cout << "[Node A] Triggering Type2 event! Starting 10-tick burst...\n";
            active_pkt2.header.magic_number = NetConfig::MAGIC_NUMBER;
            active_pkt2.header.type = PacketType::TYPE2;
            active_pkt2.header.sender = SenderId::NODE_A;
            active_pkt2.header.sequence_number = ++type2_seq; // Same seq for the whole burst
            active_pkt2.header.timestamp = sim_time;
            active_pkt2.x = std::sin(sim_time);
            active_pkt2.y = std::cos(sim_time);

            type2_burst_remaining = 10;
        }

        // Handle ongoing Type2Packet burst
        if (type2_burst_remaining > 0) {
            node.sendPacket(NetConfig::LOCALHOST, NetConfig::PORT_NODE_B, &active_pkt2, sizeof(active_pkt2));
            type2_burst_remaining--;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    return 0;
}