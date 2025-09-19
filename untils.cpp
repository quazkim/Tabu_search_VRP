// utils.cpp
#include <cmath>
#include <iostream> 
#include <vector>
#include "solution.h" // Route, Solution, VRPInstance
#include "untils.h" // evaluate_route_with_penalty
#include "insertion.h" // insert_customer_best_position, local_post_optimization
#include "vrp_parser.h" // Customer, VRPInstance
#include "solution.h" // Route, Solution
// Tính khoảng cách Euclidean giữa hai điểm
double euclidean_distance(const Customer& a, const Customer& b) {
    double dx = a.x - b.x;
    double dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}

// Tính tổng tải trọng của một tuyến
int calculate_total_demand(const std::vector<int>& customer_ids, const VRPInstance& vrp) {
    int total = 0;
    for (int id : customer_ids) {
        total += vrp.customers[id].demand;
        //std::cout << "Customer ID: " << id << ", Demand: " << vrp.customers[id].demand << std::endl;
    }
    return total;
}

// Kiểm tra một tuyến có hợp lệ hay không (không vượt quá tải trọng)
bool is_feasible_route(const std::vector<int>& customer_ids, const VRPInstance& vrp) {
    int total_demand = calculate_total_demand(customer_ids, vrp);
    double route_length = calculate_route_length(customer_ids, vrp);
    return total_demand <= vrp.capacity && (vrp.distance == 0 || route_length <= vrp.distance);
   
}


// Tính tổng độ dài của một tuyến (bắt đầu và kết thúc tại depot 0)
double calculate_route_length(const std::vector<int>& customer_ids, const VRPInstance& vrp) {
    if (customer_ids.empty()) return 0.0;
    double total = 0.0;
    int prev = 0; // depot
    for (int id : customer_ids) {
        total += vrp.distance_matrix[prev][id];
        prev = id;
    }
    total += vrp.distance_matrix[prev][0];
    // Cộng thêm service time cho mỗi khách hàng (không tính depot)
    total += customer_ids.size() * vrp.service_time;
    return total;
}