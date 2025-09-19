from scapy.all import *

# Đọc file pcap
packets = rdpcap("lab05_quan_new.pcapng")
packets = list(packets)

# Lưu ý: chỉ số trong list bắt đầu từ 0
idx_1527 = 1526  # gói số 1527
idx_1539 = 1538  # gói số 1539

# Lấy gói 1527 ra khỏi list
pkt_1527 = packets.pop(idx_1527)
# Sau khi pop, các chỉ số phía sau giảm 1, nên chèn vào idx_1539 (sau 1539 là 1539+1)
packets.insert(idx_1539 + 1, pkt_1527)

# Ghi ra file mới
wrpcap("lab05_quan_reorder.pcapng", packets)
print("Đã di chuyển gói 1527 xuống sau gói 1539 (thành 1540 mới) thành công!")