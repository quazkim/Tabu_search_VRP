// solution.cpp
#include <limits>
#include "config.h"
#include <vector>
#include <iostream>
#include <iomanip>
#include <fstream>
#include <string>
#include "solution.h" // Route, Solution, VRPInstance
#include "untils.h" // evaluate_route_with_penalty
#include "insertion.h" // insert_customer_best_position, local_post_optimization
#include "vrp_parser.h" // Customer, VRPInstance
#include "solution.h" // Route, Solution
/*struct Route {
    std::vector<int> customer_ids; // sequence of customer indices (0-based)
    int total_demand = 0;
    double total_cost = 0.0;
};
struct Solution {
    std::vector<Route> routes;
    double total_cost = 0.0;
};*/

// Evaluate a route: compute demand and cost
// Evaluate một tuyến
double evaluate_route_with_penalty(Route& route, const VRPInstance& vrp, double alpha, double beta) {
    if (route.customer_ids.empty()) {
        // Bỏ qua route rỗng
        return -1.0;
    }

    int total_demand = 0;
    double total_length = 0.0;
    int prev = 0;
    for (int cid : route.customer_ids) {
        total_demand += vrp.customers[cid].demand;
        total_length += vrp.distance_matrix[prev][cid];
        prev = cid;
    }
    total_length += vrp.distance_matrix[prev][0]; // quay về depot

    route.total_demand = total_demand;
    route.total_cost   = total_length;

    if (USE_PENALTY) {
        // Phiên bản có penalty
        double penalty = 0.0;
        if (total_demand > vrp.capacity) {
            penalty += alpha * (total_demand - vrp.capacity);
        }
        if (total_length > vrp.distance) {
            penalty += beta * (total_length - vrp.distance);
        }
        return total_length + penalty;
    } else {
        // Phiên bản không penalty: tuyến không hợp lệ → gán cost = 1e9
        if (total_demand > vrp.capacity || total_length > vrp.distance) {
            return 1e9;
        }
        return total_length;
    }
}

// Evaluate toàn bộ solution
double evaluate_solution(Solution& sol, const VRPInstance& vrp, double alpha, double beta) {
    sol.total_cost = 0.0;
    for (auto& route : sol.routes) {
        double cost = evaluate_route_with_penalty(route, vrp, alpha, beta);

        if (cost < 0) {
            // Route rỗng → bỏ qua
            continue;
        }

        if (!USE_PENALTY && cost >= 1e9) {
            // Nếu 1 tuyến không hợp lệ trong chế độ No Penalty
            sol.total_cost = 1e9;
            return sol.total_cost;
        }

        sol.total_cost += cost;
    }
    return sol.total_cost;
}




// Print solution to console
void print_solution(const Solution& sol) {
    std::cout << std::fixed << std::setprecision(2);
    for (size_t i = 0; i < sol.routes.size(); ++i) {
        std::cout << "Route #" << i + 1 << ":  ";
        for (int cid : sol.routes[i].customer_ids) {
            std::cout << cid << " ";
        }
        std::cout << "0\tCost: " << sol.routes[i].total_cost << "\n";
    }
    std::cout << "Total Cost: " << sol.total_cost << std::endl;
}

// Export solution to a .sol file
void write_solution_to_file(const Solution& sol, const std::string& filename, const std::string& vrp_name, double time) {
    std::ofstream fout(filename);
    if (!fout) {
        std::cerr << "Error writing to file: " << filename << std::endl;
        return;
    }
    fout << std::fixed << std::setprecision(2);

    fout << "Instance: " << vrp_name << "\n";
    for (size_t i = 0; i < sol.routes.size(); ++i) {
        fout << "Route #" << i + 1 << ": ";
        for (int cid : sol.routes[i].customer_ids) {
            fout << cid << " ";
        }
        fout << "\n";
    }
    fout << "Cost: " << sol.total_cost << "\n";
    fout << "Time: " << time << "\n";
    fout.close();
}