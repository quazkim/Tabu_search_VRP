#include "config.h"
#include <iostream>
#include <string>
#include "vrp_parser.h"
#include "solution.h"
#include "tabu.h"
#include "insertion.h"
#include "untils.h"
#include "initial_solution.h"
#include <vector>
#include <chrono>

using namespace std;
const int max_iterations = 5;
const int tabu_tenure = 35;


int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        std::cerr << "Usage: " << argv[0] << " path_to_instance.vrp" << std::endl;
        return 1;
    }

    std::string filename = argv[1];
    VRPInstance vrp;

    if (!read_vrp_file(filename, vrp))
    {
        return 1;
    }

    std::string instance_name = get_instance_name_from_path(filename);
    if (!read_vehicle_count(instance_name, vrp))
    {
        std::cerr << "Failed to read vehicle count for instance: " << instance_name << std::endl;
        return 1;
    }
    print_vrp_info(vrp);
    int k = vrp.vehicle_number;
    Solution sol;

    // Khởi tạo lời giải ban đầu theo logic chọn k khách gần depot nhất và tạo tuyến
    initial_solution(vrp, sol, k);

    evaluate_solution(sol, vrp, alpha, beta);
    std::cout << "Initial solution:\n";
    print_solution(sol);
    // Đo thời gian chạy Tabu Search
    auto start = std::chrono::high_resolution_clock::now();
    // Chạy Tabu Search để cải thiện
    TabuSearch tabu(vrp, max_iterations, tabu_tenure);
    Solution best = tabu.run(sol);
     auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;
    double time = elapsed.count();

    std::cout << "\nFinal solution after Tabu Search:\n";
    print_solution(best);
    std::cout << "Thời gian chạy Tabu Search: " << time << " giây\n";
    std::cout<<"Hệ số alpha: "<<alpha;
    std::cout<<"Hệ số beta: "<<beta;
    write_solution_to_file(best, "solution.sol", filename, time);
    /*sol.routes.resize(6);
    sol.routes[0].customer_ids={11, 2, 29, 21, 34, 50, 16, 49, 5};
    sol.routes[1].customer_ids={46, 32, 1, 22, 20, 35, 36, 3, 28, 31, 26, 8};
    sol.routes[2].customer_ids={12};
    sol.routes[3].customer_ids={38, 9, 30, 10, 39, 33, 45, 15, 44, 37, 17, 47};
    sol.routes[4].customer_ids={18, 13, 41, 40, 19, 42, 4};
    sol.routes[5].customer_ids={27, 48, 23, 7, 43, 24, 25, 14, 6};
    for(int i = 0; i < sol.routes.size();i++){
    int x = calculate_total_demand(sol.routes[i].customer_ids,vrp);
    cout<< x<<std::endl;
    }
    cout << "Number of routes: " << sol.routes.size() << std::endl;
   double x =  evaluate_solution(sol, vrp);
    std::cout << "optimal solution:\n"<< x << std::endl;*/
    return 0;
}
