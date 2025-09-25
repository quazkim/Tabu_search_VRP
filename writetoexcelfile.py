import openpyxl
import os

def read_sol_file(sol_filepath):
    """Đọc tên instance, cost và time từ file .sol"""
    with open(sol_filepath, 'r', encoding='utf-8') as file:
        lines = file.readlines()

    instance_name = None
    cost = None
    time = None

    for line in lines:
        if line.strip().startswith("Instance:"):
            full_path = line.strip().split(":", 1)[1].strip()
            filename_only = os.path.basename(full_path)
            instance_name = os.path.splitext(filename_only)[0]
        elif line.strip().startswith("Cost:"):
            cost = float(line.strip().split(":", 1)[1])
        elif line.strip().startswith("Time:"):
            time = float(line.strip().split(":", 1)[1])

    if instance_name is None or cost is None or time is None:
        raise ValueError("Không tìm thấy Instance, Cost hoặc Time trong file .sol")

    return instance_name, cost, time

def update_penalty_obj_and_time(excel_filepath, instance_name, cost, time):
    """Ghi cost vào cột D và time vào cột E đúng dòng có instance_name"""
    workbook = openpyxl.load_workbook(excel_filepath)
    sheet = workbook.active

    # Cột D: Penalty OBJ, Cột E: Penalty Time, Cột A: Instance
    penalty_obj_col = 4
    penalty_time_col = 5
    instance_col = 1

    found = False
    for row in range(2, sheet.max_row + 1):
        cell_value = str(sheet.cell(row=row, column=instance_col).value).strip()
        if cell_value == instance_name:
            sheet.cell(row=row, column=penalty_obj_col, value=cost)
            sheet.cell(row=row, column=penalty_time_col, value=time)
            found = True
            break

    if not found:
        raise ValueError(f"Không tìm thấy instance '{instance_name}' trong file Excel.")

    workbook.save(excel_filepath)
    print(f"✅ Đã cập nhật Penalty OBJ và Time cho {instance_name}: OBJ={cost}, Time={time}")

# === CẤU HÌNH FILE ===
sol_filepath = r"c:\LabDrone\Taburoute VRP\solution.sol"
excel_filepath = r"c:\LabDrone\Taburoute VRP\final_result.xlsx"

# === XỬ LÝ ===
instance_name, cost, time = read_sol_file(sol_filepath)
update_penalty_obj_and_time(excel_filepath, instance_name, cost, time)
