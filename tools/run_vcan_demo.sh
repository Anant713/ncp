#!/usr/bin/env bash
set -euo pipefail

# Create vcan0 if needed
sudo modprobe vcan || true
sudo ip link add dev vcan0 type vcan 2>/dev/null || true
sudo ip link set up vcan0

# Build
cmake -S . -B build -DNCP_PLATFORM_LINUX=ON -DNCP_PLATFORM_STM32=OFF -DNCP_BUILD_TESTS=OFF
cmake --build build -j

# Run RX in background, TX once
./build/ncp_socketcan_rx &
RX_PID=$!
sleep 0.2

./build/ncp_socketcan_tx

sleep 0.2
kill ${RX_PID} || true
echo "vcan demo done."
