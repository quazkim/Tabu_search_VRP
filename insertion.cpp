// insertion.cpp
#include "config.h"
#include <vector>
#include <limits>
#include <algorithm>
#include "solution.h" // Route, Solution, VRPInstance
#include "untils.h" // evaluate_route_with_penalty
#include "insertion.h" // insert_customer_best_position, local_post_optimization
#include "vrp_parser.h" // Customer, VRPInstance
#include "solution.h" // Route, Solution



// GENI-like insertion: insert customer into best position in given route
void insert_customer_best_position(Route& route, int customer_id, const VRPInstance& vrp, double alpha, double beta) {
    double best_cost = std::numeric_limits<double>::max();
    size_t best_pos = 0;

    // Try all positions to insert customer
    for (size_t i = 0; i <= route.customer_ids.size(); ++i) {
        std::vector<int> temp = route.customer_ids;
        temp.insert(temp.begin() + i, customer_id);

        Route test;
        test.customer_ids = temp;
        double cost = evaluate_route_with_penalty(test, vrp, alpha, beta); // truyền test

        if (cost < best_cost) {
            best_cost = cost;
            best_pos = i;
        }
    }

    // Insert at best position
    route.customer_ids.insert(route.customer_ids.begin() + best_pos, customer_id);
    evaluate_route_with_penalty(route, vrp, alpha, beta); // truyền route sau khi đã chèn
}

// US-like local post-optimization: remove and reinsert each customer
void local_post_optimization(Route& route, const VRPInstance& vrp, double alpha, double beta) {
    bool improved = true;
    while (improved) {
        improved = false;
        for (size_t i = 0; i < route.customer_ids.size(); ++i) {
            int cust = route.customer_ids[i];
            std::vector<int> temp = route.customer_ids;
            temp.erase(temp.begin() + i);

            double best_cost = std::numeric_limits<double>::max();
            size_t best_pos = 0;

            for (size_t j = 0; j <= temp.size(); ++j) {
                std::vector<int> trial = temp;
                trial.insert(trial.begin() + j, cust);

                Route test;
                test.customer_ids = trial;
                double cost = evaluate_route_with_penalty(test,  vrp,  alpha, beta);
                if (cost < best_cost) {
                    best_cost = cost;
                    best_pos = j;
                }
            }

            if (best_cost < route.total_cost) {
                route.customer_ids.erase(route.customer_ids.begin() + i);
                route.customer_ids.insert(route.customer_ids.begin() + best_pos, cust);
                evaluate_route_with_penalty(route,  vrp,  alpha, beta);
                improved = true;
            }
        }
    }
}
