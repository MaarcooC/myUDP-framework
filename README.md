# myUDP-framework

A lightweight, low-latency, non-blocking UDP communication framework written in C++17 for Linux (POSIX sockets). Designed as a reusable foundational networking layer for real-time simulations, telemetry systems, and distributed control loops.

## Features

* **Zero-Overhead Binary Protocol:** Uses `#pragma pack(push, 1)` fixed-size structs with explicit integer widths (`uint32_t`, `int32_t`, `double`) to eliminate serialization overhead and prevent compiler memory padding issues.
* **Non-Blocking I/O (`O_NONBLOCK`):** Sockets never freeze or block the main execution loop when the network buffer is empty.
* **Queue Draining Pattern:** Demonstrates how to drain the entire OS socket buffer on every loop tick to always work with the freshest available data.
* **Out-of-Order & Duplicate Protection:** Uses monotonically increasing `sequence_number` counters per packet stream to discard stale or duplicate packets.
* **Selective Reliability (Burst Transmission):** Implements a 10-tick burst pattern for critical discrete events (`Type2Packet`), paired with receiver-side deduplication so commands execute once even under packet loss.
* **RAII Socket Management:** `UdpNode` safely encapsulates the Linux socket file descriptor, disables copy semantics to prevent double-closes, and automatically cleans up resources on destruction.

## Project Structure

```text
myUDP-framework/
├── include/
│   ├── NetworkConfig.h   # Port directory, localhost IP, buffer sizes, and magic number
│   ├── Protocol.h        # Packed binary PacketHeader and payload structs
│   ├── UdpNode.h         # POSIX UDP socket wrapper class declaration
│   └── UdpNode.cpp       # POSIX UDP socket wrapper implementation
├── sender.cpp            # Example Node A: streams continuous telemetry & triggers burst events
└── receiver.cpp          # Example Node B: drains socket queue, filters stale packets, deduplicates bursts
```

# Architecture Overview

## 1. Packet Structure

Every datagram sent over the network begins with a fixed **18-byte `PacketHeader`**.

| Field             | Type                     | Size | Description                                                                        |
| ----------------- | ------------------------ | ---- | ---------------------------------------------------------------------------------- |
| `magic_number`    | `uint32_t`               | 4 B  | Protocol signature (`0x53544152` / `"STAR"`) used to filter out unrelated traffic. |
| `type`            | `PacketType` (`uint8_t`) | 1 B  | Identifies the payload structure (`TYPE1`, `TYPE2`).                               |
| `sender`          | `SenderId` (`uint8_t`)   | 1 B  | Identifies the originating node (`NODE_A`, `NODE_B`).                              |
| `sequence_number` | `uint32_t`               | 4 B  | Monotonic counter used to reject out-of-order or duplicate packets.                |
| `timestamp`       | `double`                 | 8 B  | Simulation or sender timestamp in seconds.                                         |

## 2. Communication Patterns

### Continuous Streams (`Type1Packet`)

- Sent at every loop tick (10 Hz in the demo).
- If a packet is dropped, it is simply ignored since fresh state data arrives on the next tick.
- Stale packets (`seq <= last_seq`) are discarded.

### Discrete Events (`Type2Packet`)

- Critical one-off events are repeated across **10 consecutive ticks**, using the same `sequence_number`.
- The receiver executes the event only on its first arrival.
- Remaining duplicates are silently discarded.

## 3. Build & Run (Linux)

### Prerequisites

- Linux OS (POSIX sockets).
- `g++` with C++17 support.

### Compilation

Compile the sender and receiver using the following commands:

```
g++ -std=c++17 -O2 -Wall -Wextra sender.cpp include/UdpNode.cpp -o sender

g++ -std=c++17 -O2 -Wall -Wextra receiver.cpp include/UdpNode.cpp -o receiver
```

### Execution

Open two separate terminal windows.

Since the sockets are non-blocking, the processes can be started, stopped, or restarted in any order without crashing.

**Terminal 1 — Receiver (Port 5002):**

```
./receiver
```

**Terminal 2 — Sender (Port 5001):**

```
./sender
```

### Expected Output (`receiver`)

```
[Node B] Listening on port 5002
[Node B] Seq: 1 | T: 0.1s | X: 1 | Y: 10
[Node B] Seq: 2 | T: 0.2s | X: 2 | Y: 20
...
[Node B] Seq: 29 | T: 2.9s | X: 29 | Y: 290

>>> [Node B] RECEIVED TYPE2 | X: 0.14112 | Y: -0.989992 (Seq: 1) <<<

[Node B] Seq: 30 | T: 3s | X: 30 | Y: 300
```

> **Note:** At tick 30, the sender transmits the `Type2Packet` 10 times in a row, while the receiver processes and prints it strictly once.

## 4. Extending the Framework

### Adding New Nodes

1. Register new UDP ports in `include/NetworkConfig.h`.
2. Add the corresponding IDs to `SenderId` in `include/Protocol.h`.

### Adding New Message Types

1. Define a new structure using `#pragma pack(push, 1)`, starting with `PacketHeader`.
2. Add a corresponding entry to `PacketType`.
3. Implement the message handling logic inside the receiver's `while (node.receivePacket(...))` loop.