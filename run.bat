@echo off
REM Biên dịch
g++ -std=c++17 -O2 -o main.exe main.cpp initial_solution.cpp insertion.cpp solution.cpp tabu.cpp untils.cpp vrp_parser.cpp config.cpp

REM Đường dẫn chứa file CMT1..CMT14.vrp
set VRP_PATH=C:\LabDrone\Taburoute VRP\Vrp-Set-CMT\CMT

REM Lặp qua 14 instance
for /L %%i in (1,1,14) do (
    echo Mở terminal cho CMT%%i ...
    start cmd /k main.exe "%VRP_PATH%" "CMT%%i"
)

REM Sau khi các terminal đã chạy xong, cập nhật kết quả vào Excel
echo =================================
echo Ghi kết quả vào Excel...
echo =================================
python writetoexcelfile.py

pause

