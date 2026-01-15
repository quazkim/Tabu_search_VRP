import openpyxl
from openpyxl.styles import Font, Alignment, Border, Side, PatternFill
import os
import re
from collections import defaultdict

# Kết quả đã công bố (Best Known Solutions)
PUBLIC_RESULTS = {
    # CMT instances
    'CMT1': 524.93,
    'CMT2': 835.262,
    'CMT3': 826.137,
    'CMT4': 1028.42,
    'CMT5': 1291.29,
    'CMT6': 555.43,
    'CMT7': 909.675,
    'CMT8': 865.945,
    'CMT9': 1162.55,
    'CMT10': 1395.85,
    'CMT11': 1042.12,
    'CMT12': 819.558,
    'CMT13': 1541.14,
    'CMT14': 866.365,
    # A instances
    'A-n32-k5': 784,
    'A-n33-k5': 661,
    'A-n33-k6': 742,
    'A-n34-k5': 778,
    'A-n36-k5': 799,
    'A-n37-k5': 669,
    'A-n37-k6': 949,
    'A-n38-k5': 730,
    'A-n39-k5': 822,
    'A-n39-k6': 831,
    'A-n44-k6': 937,
    'A-n45-k6': 944,
    'A-n45-k7': 1146,
    'A-n46-k7': 914,
    'A-n48-k7': 1073,
    'A-n53-k7': 1010,
    'A-n54-k7': 1167,
    'A-n55-k9': 1073,
    'A-n60-k9': 1354,
    'A-n61-k9': 1034,
    'A-n62-k8': 1288,
    'A-n63-k10': 1314,
    'A-n63-k9': 1616,
    'A-n64-k9': 1401,
    'A-n65-k9': 1174,
    'A-n69-k9': 1159,
    'A-n80-k10': 1763,
}

def read_sol_file(sol_filepath):
    """Đọc dữ liệu từ file .sol"""
    with open(sol_filepath, 'r', encoding='utf-8') as file:
        lines = file.readlines()

    instance_name = vehicle_count = penalty_mode = alpha = beta = cost = time_val = None
    iter_stop = tabu_tenure = None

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
        elif line.startswith("Iter stop:"):
            iter_stop = int(line.split(":", 1)[1].strip())
        elif line.startswith("Tabu tenure:"):
            tabu_tenure = int(line.split(":", 1)[1].strip())
        elif line.startswith("Total Cost:"):
            cost = float(line.split(":", 1)[1].strip())
        elif line.startswith("Time:"):
            time_val = float(line.split(":", 1)[1].strip())

    return {
        'instance': instance_name,
        'vehicle_count': vehicle_count,
        'penalty_mode': penalty_mode,
        'alpha': alpha,
        'beta': beta,
        'iter_stop': iter_stop,
        'tabu_tenure': tabu_tenure,
        'cost': cost,
        'time': time_val
    }


def collect_results(sol_folder="."):
    """Thu thập tất cả kết quả từ các file .sol"""
    # Dictionary: (instance, mode) -> list of {cost, time, run}
    results = defaultdict(list)
    
    for fname in os.listdir(sol_folder):
        if fname.endswith(".sol"):
            filepath = os.path.join(sol_folder, fname)
            try:
                data = read_sol_file(filepath)
                if data['instance'] and data['cost']:
                    key = (data['instance'], data['penalty_mode'])
                    results[key].append({
                        'cost': data['cost'],
                        'time': data['time'],
                        'vehicle_count': data['vehicle_count'],
                        'filename': fname
                    })
            except Exception as e:
                print(f"⚠️ Lỗi đọc file {fname}: {e}")
    
    return results


def create_summary_excel(excel_filepath, sol_folder="."):
    """Tạo file Excel tổng hợp kết quả"""
    results = collect_results(sol_folder)
    
    wb = openpyxl.Workbook()
    
    # ===== Sheet 1: Tổng hợp (Best cost mỗi instance) =====
    sheet_summary = wb.active
    sheet_summary.title = "Summary"
    
    # Header style
    header_font = Font(bold=True, color="FFFFFF")
    header_fill = PatternFill(start_color="4472C4", end_color="4472C4", fill_type="solid")
    thin_border = Border(
        left=Side(style='thin'),
        right=Side(style='thin'),
        top=Side(style='thin'),
        bottom=Side(style='thin')
    )
    
    # Headers
    headers = ["Instance", "Vehicles", "Penalty Mode - Best Cost", "Penalty Mode - Avg Cost", 
               "Penalty Mode - Time", "Hard Mode - Best Cost", "Hard Mode - Avg Cost", 
               "Hard Mode - Time", "Overall Best", "Public Result", "Gap (%)"]
    sheet_summary.append(headers)
    
    for col, header in enumerate(headers, 1):
        cell = sheet_summary.cell(row=1, column=col)
        cell.font = header_font
        cell.fill = header_fill
        cell.alignment = Alignment(horizontal='center')
        cell.border = thin_border
    
    # Lấy danh sách instance duy nhất
    instances = sorted(set(key[0] for key in results.keys()))
    
    for instance in instances:
        penalty_data = results.get((instance, 1), [])
        hard_data = results.get((instance, 0), [])
        
        # Tính toán cho Penalty mode
        if penalty_data:
            penalty_best = min(d['cost'] for d in penalty_data)
            penalty_avg = sum(d['cost'] for d in penalty_data) / len(penalty_data)
            penalty_time = sum(d['time'] for d in penalty_data) / len(penalty_data)
            vehicles = penalty_data[0]['vehicle_count']
        else:
            penalty_best = penalty_avg = penalty_time = None
            vehicles = None
        
        # Tính toán cho Hard mode
        if hard_data:
            hard_best = min(d['cost'] for d in hard_data)
            hard_avg = sum(d['cost'] for d in hard_data) / len(hard_data)
            hard_time = sum(d['time'] for d in hard_data) / len(hard_data)
            if vehicles is None:
                vehicles = hard_data[0]['vehicle_count']
        else:
            hard_best = hard_avg = hard_time = None
        
        # Overall best
        all_costs = []
        if penalty_best: all_costs.append(penalty_best)
        if hard_best: all_costs.append(hard_best)
        overall_best = min(all_costs) if all_costs else None
        
        # Public result và Gap
        public_result = PUBLIC_RESULTS.get(instance, None)
        if overall_best and public_result:
            gap = ((overall_best - public_result) / public_result) * 100
        else:
            gap = None
        
        row = [
            instance,
            vehicles,
            round(penalty_best, 2) if penalty_best else "-",
            round(penalty_avg, 2) if penalty_avg else "-",
            round(penalty_time, 2) if penalty_time else "-",
            round(hard_best, 2) if hard_best else "-",
            round(hard_avg, 2) if hard_avg else "-",
            round(hard_time, 2) if hard_time else "-",
            round(overall_best, 2) if overall_best else "-",
            round(public_result, 2) if public_result else "-",
            round(gap, 2) if gap is not None else "-"
        ]
        sheet_summary.append(row)
    
    # Auto-adjust column widths
    for col in sheet_summary.columns:
        max_length = 0
        column = col[0].column_letter
        for cell in col:
            try:
                if len(str(cell.value)) > max_length:
                    max_length = len(str(cell.value))
            except:
                pass
        sheet_summary.column_dimensions[column].width = max_length + 2
    
    # ===== Sheet 2: Chi tiết tất cả runs =====
    sheet_detail = wb.create_sheet(title="All Runs")
    
    detail_headers = ["Instance", "Mode", "Run", "Cost", "Time (s)", "Vehicles"]
    sheet_detail.append(detail_headers)
    
    for col, header in enumerate(detail_headers, 1):
        cell = sheet_detail.cell(row=1, column=col)
        cell.font = header_font
        cell.fill = header_fill
        cell.alignment = Alignment(horizontal='center')
    
    for (instance, mode), runs in sorted(results.items()):
        mode_str = "Penalty" if mode == 1 else "Hard"
        for i, run in enumerate(runs, 1):
            sheet_detail.append([
                instance,
                mode_str,
                i,
                round(run['cost'], 2),
                round(run['time'], 2) if run['time'] else "-",
                run['vehicle_count']
            ])
    
    # Auto-adjust column widths for detail sheet
    for col in sheet_detail.columns:
        max_length = 0
        column = col[0].column_letter
        for cell in col:
            try:
                if len(str(cell.value)) > max_length:
                    max_length = len(str(cell.value))
            except:
                pass
        sheet_detail.column_dimensions[column].width = max_length + 2
    
    # Lưu file
    wb.save(excel_filepath)
    print(f"\n✅ Đã tạo file Excel: {excel_filepath}")
    print(f"   - Sheet 'Summary': Tổng hợp best/avg cost mỗi instance")
    print(f"   - Sheet 'All Runs': Chi tiết tất cả các runs")
    print(f"   - Tổng số instance: {len(instances)}")
    print(f"   - Tổng số runs: {sum(len(v) for v in results.values())}")


if __name__ == "__main__":
    excel_path = "vrp_results.xlsx"
    sol_folder = "."
    create_summary_excel(excel_path, sol_folder)
