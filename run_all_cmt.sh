#!/bin/bash

# Script chạy 14 bộ CMT song song với 14 terminal windows
# Mỗi terminal chạy 1 instance CMT

cd "/Users/kimquan/LabDrone/Taburoute VRP"

# Compile trước
echo "Compiling..."
g++ -std=c++17 -O2 -o main.exe main.cpp initial_solution.cpp insertion.cpp solution.cpp tabu.cpp untils.cpp vrp_parser.cpp config.cpp

if [ $? -ne 0 ]; then
    echo "Compile failed!"
    exit 1
fi

echo "Starting 14 CMT instances in separate terminals..."

# Mở 14 terminal windows, mỗi cái chạy 1 instance CMT
for i in {1..14}; do
    osascript -e "tell application \"Terminal\" to do script \"cd '/Users/kimquan/LabDrone/Taburoute VRP' && ./main.exe 'Vrp-Set-CMT/CMT' CMT$i 2>&1 | tee CMT${i}_output.txt\""
    echo "Started CMT$i"
done

echo ""
echo "All 14 instances started!"
echo "Output files: CMT1_output.txt ... CMT14_output.txt"
