#include "config.h"
#include <iostream>
#include <vector>
#include <algorithm>
#include <cmath>
#include "vrp_parser.h"
#include "solution.h"
#include "untils.h"
#include "initial_solution.h"
using namespace std;
vector<int> select_k_closest_customer(int customer_id, const VRPInstance& vrp, int k) {
    vector<pair<int, double>> distances;
    for (int i = 1; i < vrp.customers.size(); ++i) {
        if (i != customer_id) {
            double dist = euclidean_distance(vrp.customers[customer_id], vrp.customers[i]);
            distances.emplace_back(i, dist);
        }
    }
    sort(distances.begin(), distances.end(), [](const pair<int, double>& a, const pair<int, double>& b) {
        return a.second < b.second;
    });

    vector<int> closest_customers;
    for (int i = 0; i < k && i < (int)distances.size(); ++i) {
        closest_customers.push_back(distances[i].first);
    }
    return closest_customers;
}

void initial_solution(const VRPInstance& vrp, Solution& sol, int k) {
    sol.routes.resize(k);
    vector<bool> visited(vrp.customers.size(), false);
    visited[0] = true;

    vector<int> selected_customers = select_k_closest_customer(0, vrp, k);
    for (int i = 0; i < k; ++i) {
        int customer_id = selected_customers[i];
        visited[customer_id] = true;

        Route route;
        route.customer_ids.push_back(0);
        route.customer_ids.push_back(customer_id);
        route.total_demand = vrp.customers[customer_id].demand;
        route.total_cost = euclidean_distance(vrp.customers[0], vrp.customers[customer_id]);

        sol.routes[i] = route;
    }

    for (int cust_id = 1; cust_id < (int)vrp.customers.size(); ++cust_id) {
        if (visited[cust_id]) continue;

        double best_increase = 1e9;
        int best_route = -1;
        int best_pos = -1;

        for (int r = 0; r < k; ++r) {
            const Route& route = sol.routes[r];
            if (route.total_demand + vrp.customers[cust_id].demand > vrp.capacity)
                continue;

            for (int pos = 1; pos <= (int)route.customer_ids.size(); ++pos) {
                int prev_cust = route.customer_ids[pos - 1];
                int next_cust = (pos == (int)route.customer_ids.size()) ? 0 : route.customer_ids[pos];

                double cost_before = euclidean_distance(vrp.customers[prev_cust], vrp.customers[next_cust]);
                double cost_after = euclidean_distance(vrp.customers[prev_cust], vrp.customers[cust_id]) +
                                    euclidean_distance(vrp.customers[cust_id], vrp.customers[next_cust]);

                double increase = cost_after - cost_before;

                if (increase < best_increase) {
                    best_increase = increase;
                    best_route = r;
                    best_pos = pos;
                }
            }
        }

        if (best_route != -1) {
            Route& route = sol.routes[best_route];
            route.customer_ids.insert(route.customer_ids.begin() + best_pos, cust_id);
            route.total_demand += vrp.customers[cust_id].demand;
            route.total_cost += best_increase;
            visited[cust_id] = true;
        } else {
            std::cerr << "Không thể gán khách hàng " << cust_id << " do vượt tải trọng.\n";
        }
    }
}

