import openpyxl
import os

def read_sol_file(sol_filepath):
    """Đọc dữ liệu từ file .sol"""
    with open(sol_filepath, 'r', encoding='utf-8') as file:
        lines = file.readlines()

    instance_name = vehicle_count = penalty_mode = alpha = beta = cost = time = None

    for line in lines:
        line = line.strip()
        if line.startswith("Instance:"):
            full_path = line.split(":", 1)[1].strip()
            instance_name = os.path.splitext(os.path.basename(full_path))[0]
        elif line.startswith("Vehicle count:"):
            vehicle_count = int(line.split(":", 1)[1].strip())
        elif line.startswith("Penalty mode:"):
            penalty_mode = int(line.split(":", 1)[1].strip())
        elif line.startswith("Alpha:"):
            parts = line.split("|")
            alpha = float(parts[0].split(":",1)[1].strip())
            beta  = float(parts[1].split(":",1)[1].strip())
        elif line.startswith("Total Cost:"):
            cost = float(line.split(":", 1)[1].strip())
        elif line.startswith("Time:"):
            time = float(line.split(":", 1)[1].strip())

    if instance_name is None or vehicle_count is None or penalty_mode is None \
       or alpha is None or beta is None or cost is None or time is None:
        raise ValueError(f"Thiếu dữ liệu trong file {sol_filepath}")

    return instance_name, vehicle_count, penalty_mode, alpha, beta, cost, time


def update_excel(excel_filepath, sol_filepath):
    """Thêm dòng mới vào Excel theo dữ liệu trong file .sol"""
    # Lấy dữ liệu từ file .sol
    instance_name, vehicle_count, penalty_mode, alpha, beta, cost, time = read_sol_file(sol_filepath)

    # Mở workbook, nếu chưa tồn tại thì tạo mới
    if os.path.exists(excel_filepath):
        wb = openpyxl.load_workbook(excel_filepath)
        sheet = wb.active
    else:
        wb = openpyxl.Workbook()
        sheet = wb.active
        # Viết header
        sheet.append(["Instance", "Vehicle count", "Penalty mode", "Alpha", "Beta", "Cost", "Time"])

    # Thêm dòng mới
    sheet.append([instance_name, vehicle_count, penalty_mode, alpha, beta, cost, time])

    # Lưu file
    wb.save(excel_filepath)
    mode_str = "Penalty" if penalty_mode==1 else "No Penalty"
    print(f"✅ {instance_name} | Mode {mode_str} → OBJ={cost}, Time={time}")


# =====================
# Ví dụ chạy cho nhiều file .sol
excel_path = r"c:\LabDrone\Taburoute VRP\final_result.xlsx"
sol_folder = r"c:\LabDrone\Taburoute VRP"

for fname in os.listdir(sol_folder):
    if fname.endswith(".sol"):
        update_excel(excel_path, os.path.join(sol_folder, fname))
