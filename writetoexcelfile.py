import openpyxl
import os

def read_sol_file(sol_filepath):
    """Đọc tên instance và giá trị Cost từ file .sol"""
    with open(sol_filepath, 'r', encoding='utf-8') as file:
        lines = file.readlines()

    instance_name = None
    cost = None

    for line in lines:
        if line.strip().startswith("Instance:"):
            full_path = line.strip().split(":", 1)[1].strip()
            filename_only = os.path.basename(full_path)
            instance_name = os.path.splitext(filename_only)[0]
        elif line.strip().startswith("Cost:"):
            cost = float(line.strip().split(":", 1)[1])

    if instance_name is None or cost is None:
        raise ValueError("Không tìm thấy Instance hoặc Cost trong file .sol")

    return instance_name, cost

def update_our_obj_column(excel_filepath, instance_name, cost):
    """Ghi cost vào cột 'OUR OBJ' đúng dòng có instance_name"""
    workbook = openpyxl.load_workbook(excel_filepath)
    sheet = workbook.active

    # Tìm cột "INSTA(C)E" và "OUR OBJ"
    instance_col = None
    our_obj_col = None
    for col in range(1, sheet.max_column + 1):
        header = str(sheet.cell(row=1, column=col).value).strip().upper()
        if header.startswith("INSTA"):
            instance_col = col
        if header.replace(" ", "") == "OUROBJ":
            our_obj_col = col

    if instance_col is None or our_obj_col is None:
        raise ValueError("Không tìm thấy cột 'INSTA...' hoặc 'OUR OBJ' trong file Excel.")

    # Tìm dòng chứa instance_name
    found = False
    for row in range(2, sheet.max_row + 1):
        cell_value = str(sheet.cell(row=row, column=instance_col).value).strip()
        if cell_value == instance_name:
            sheet.cell(row=row, column=our_obj_col, value=cost)
            found = True
            break

    if not found:
        raise ValueError(f"Không tìm thấy instance '{instance_name}' trong file Excel.")

    workbook.save(excel_filepath)
    print(f"✅ Đã cập nhật OUR OBJ cho {instance_name} = {cost}")

# === CẤU HÌNH FILE ===
sol_filepath = r"c:\LabDrone\Taburoute VRP\solution.sol"          # File kết quả đầu ra
excel_filepath = r"c:\LabDrone\Taburoute VRP\final_result.xlsx"         # File Excel xuất ra

# === XỬ LÝ ===
instance_name, cost = read_sol_file(sol_filepath)
update_our_obj_column(excel_filepath, instance_name, cost)
