import openpyxl
import os

def read_sol_file(sol_filepath):
    """Đọc instance, cost, time từ file .sol"""
    with open(sol_filepath, 'r', encoding='utf-8') as file:
        lines = file.readlines()

    instance_name = cost = time = None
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
        raise ValueError("Không tìm thấy dữ liệu trong file .sol")
    return instance_name, cost, time

def update_excel(excel_filepath, sol_filepath):
    """Cập nhật Excel theo dữ liệu trong file .sol"""
    # Lấy instance_name, cost, time
    instance_name, cost, time = read_sol_file(sol_filepath)

    # Parse mode và run từ tên file .sol
    fname = os.path.basename(sol_filepath).lower()
    if "penalty" in fname:
        use_penalty = True
    elif "hard" in fname or "nop" in fname:
        use_penalty = False
    else:
        raise ValueError(f"Không xác định được mode từ tên file: {fname}")

    # run number
    import re
    m = re.search(r"run(\d+)", fname)
    if not m:
        raise ValueError(f"Không tìm thấy số run trong tên file: {fname}")
    run = int(m.group(1))
    if not (1 <= run <= 10):
        raise ValueError("Run phải nằm trong khoảng 1..10")

    # Mở Excel
    wb = openpyxl.load_workbook(excel_filepath)
    sheet = wb.active

    # Tìm hàng theo instance
    row_idx = None
    for row in range(2, sheet.max_row + 1):
        cell_value = str(sheet.cell(row=row, column=1).value).strip()
        if cell_value == instance_name:
            row_idx = row
            break
    if row_idx is None:
        raise ValueError(f"Không tìm thấy instance {instance_name} trong Excel")

    # Xác định cột
    if use_penalty:
        start_col = 2   # B
    else:
        start_col = 22  # V

    obj_col = start_col + (run - 1) * 2
    time_col = obj_col + 1

    # Ghi dữ liệu
    sheet.cell(row=row_idx, column=obj_col, value=cost)
    sheet.cell(row=row_idx, column=time_col, value=time)

    wb.save(excel_filepath)
    mode = "Penalty" if use_penalty else "No Penalty"
    print(f"✅ {instance_name} | Run {run} | {mode} → OBJ={cost}, Time={time}")

# =====================
# Ví dụ chạy cho nhiều file .sol
excel_path = r"c:\LabDrone\Taburoute VRP\final_result.xlsx"
sol_folder = r"c:\LabDrone\Taburoute VRP"

for fname in os.listdir(sol_folder):
    if fname.endswith(".sol"):
        update_excel(excel_path, os.path.join(sol_folder, fname))

