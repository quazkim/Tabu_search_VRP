@echo off
REM Bước 1: Biên dịch
g++ -std=c++17 -O2 -o main.exe main.cpp initial_solution.cpp insertion.cpp solution.cpp tabu.cpp untils.cpp vrp_parser.cpp config.cpp

REM Bước 2: Chạy chương trình C++
.\main.exe "C:\LabDrone\Taburoute VRP\Vrp-Set-CMT\CMT\CMT8.vrp"

REM Bước 3: Ghi kết quả ra Excel bằng Python
python writetoexcelfile.py

pause
