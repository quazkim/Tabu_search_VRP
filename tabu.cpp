#include "config.h"
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <limits>
#include <algorithm>
#include <iostream>
#include <numeric>
#include "solution.h"
#include "insertion.h"
#include "untils.h"
#include "vrp_parser.h"
#include "tabu.h"
using namespace std;
TabuSearch::TabuSearch(const VRPInstance &instance, int max_iters, int tabu_tenure)
    : vrp(instance), max_iterations(max_iters), tabu_tenure(tabu_tenure) {}

Solution TabuSearch::run(const Solution &initial_solution)
{
    Solution current_solution = initial_solution;
    Solution best_solution = initial_solution;
    evaluate_solution(current_solution, vrp, alpha, beta);
    evaluate_solution(best_solution, vrp, alpha, beta);

    int no_improvement = 0;
    const int max_no_improvement = 5000;
    const int num_moves = 3;
    const double delta1 = 0.5, delta2 = 0.3, delta3 = 0.2;
    const double delta = 0.3; // tốc độ điều chỉnh
    const double alpha_min = 0.1, alpha_max = 100.0;
    const double beta_min = 0.1, beta_max = 100.0;
    std::vector<double> weights(num_moves, 1.0);
    std::vector<double> scores(num_moves, 0.0);
    std::vector<int> used_count(num_moves, 0);
    int segment_length = 120;

    for (int iter = 0; iter < max_iterations; ++iter)
    {
        std::cout << "Iteration " << iter << std::endl;
        Move best_move(0, -1, -1, -1, -1, -1, -1);
        double best_delta = std::numeric_limits<double>::max();
        bool move_found = false;
        int move_index = select_move_index(weights);
        std::cout << "Selected move index: " << move_index << std::endl;
        // Adaptive neighborhood
        if (move_index == 0)
        {
            find_best_move_10(current_solution, best_solution, best_delta, best_move, move_found, iter);
        }
        else if (move_index == 1)
        {
            find_best_move_11(current_solution, best_solution, best_delta, best_move, move_found, iter);
        }
        else if (move_index == 2)
        {
            find_best_move_2opt_cross(current_solution, best_solution, best_delta, best_move, move_found, iter);
        }
        std::cout << "Done searching for move index: " << move_index << " Move_found: " << move_found << std::endl;
        std::cout << "Best move: from route " << best_move.from_route
                  << " to route " << best_move.to_route
                  << " with customer " << best_move.customer_id
                  << " | Best delta: " << best_delta << std::endl;
        // Lưu lại cost trước khi move
        double previous_cost = current_solution.total_cost;

        // Áp dụng move tốt nhất nếu tìm được
        if (move_found)
        {
            std::cout << "check move found" << std::endl;
            apply_move(current_solution, best_move, move_index);
            std::cout << "check apply move" << std::endl;
            evaluate_solution(current_solution, vrp, alpha, beta);
            std::cout << "check evaluate solution" << std::endl;
            used_count[move_index]++;
            if (current_solution.total_cost < best_solution.total_cost)
            {
                scores[move_index] += delta1;
            }
            else if (current_solution.total_cost < previous_cost)
            {
                scores[move_index] += delta2;
            }
            else
            {
                scores[move_index] += delta3;
            }

            if (current_solution.total_cost < best_solution.total_cost)
            {
                best_solution = current_solution;
                no_improvement = 0;
            }
            else
            {
                no_improvement++;
            }

            add_tabu(best_move, iter);
            recently_moved_customers.insert(best_move.customer_id);
        }
        else
        {
            no_improvement++;
            std::cout << "No valid move found at iteration " << iter << std::endl;
        }
        std::cout << "Check" << std::endl;
        // Giới hạn số khách hàng theo dõi
        if (recently_moved_customers.size() > tabu_tenure / 2)
        {
            std::cout << "Removing oldest customer from recently moved set." << std::endl;
            recently_moved_customers.erase(recently_moved_customers.begin());
        }

        // Dừng sớm nếu không cải thiện
        if (no_improvement >= max_no_improvement)
        {
            std::cout << "Early stopping at iteration " << iter << std::endl;
            break;
        }

        log_tabu_list(iter);
        std::cout << "Iteration " << iter << ": Best cost = " << best_solution.total_cost << std::endl;

        // Cập nhật weights sau mỗi segment
        if ((iter + 1) % segment_length == 0)
        {
            const double delta4 = 0.5;
            for (int i = 0; i < num_moves; ++i)
            {
                if (used_count[i] > 0)
                    weights[i] = (1 - delta4) * weights[i] + delta4 * (scores[i] / used_count[i]);
                scores[i] = 0.0;
                used_count[i] = 0;
            }
        }
        std::cout << "Iter " << iter << " | move_found: " << move_found << " | best_delta: " << best_delta << " | move index: " << move_index << std::endl;
        if (is_feasible_solution(best_solution, vrp))
        {

            if (violate_capacity(best_solution, vrp))
            {
                alpha = std::min(alpha * (1 + delta), alpha_max);
            }
            else
            {
                alpha = std::max(alpha * (1 - delta), alpha_min);
            }
            if (violate_length(best_solution, vrp))
            {
                beta = std::min(beta * (1 + delta), beta_max);
            }
            else
            {
                beta = std::max(beta * (1 - delta), beta_min);
            }
        }
        else
        {
            // Nếu nghiệm khả thi, giảm nhẹ alpha và beta
            alpha = std::max(alpha * (1 - delta), alpha_min);
            beta = std::max(beta * (1 - delta), beta_min);
        }
    }
    return best_solution;
}

std::string TabuSearch::move_key(const Move &move) const
{
    if (move.type == 0) // 1-0
        return "10-" + std::to_string(move.customer_id) + "-" +
               std::to_string(move.from_route) + "-" + std::to_string(move.to_route);
    if (move.type == 1) // 1-1
        return "11-" + std::to_string(move.customer_id) + "-" +
               std::to_string(move.from_route) + "-" +
               std::to_string(move.customer_id2) + "-" +
               std::to_string(move.to_route);
    if (move.type == 2) // 2-opt cross
        return "2opt-" + std::to_string(move.from_route) + "-" +
               std::to_string(move.i) + "-" +
               std::to_string(move.to_route) + "-" +
               std::to_string(move.j);
    return "";
}

void TabuSearch::add_tabu(const Move &move, int current_iter)
{
    std::string key = move_key(move);
    tabu_list[key] = current_iter + tabu_tenure;
    recently_moved_customers.insert(move.customer_id);
}

bool TabuSearch::is_tabu(const Move &move, int current_iter) const
{
    std::string key = move_key(move);
    auto it = tabu_list.find(key);
    if (it != tabu_list.end() && current_iter < it->second)
    {
        return true;
    }
    else
    {
        return false;
    }
}
void TabuSearch::apply_move_10(Solution &solution, const Move &move)
{
    auto &from_route = solution.routes[move.from_route];
    auto &to_route = solution.routes[move.to_route];

    // 1. Xóa khách hàng khỏi route nguồn
    auto it = std::find(from_route.customer_ids.begin(), from_route.customer_ids.end(), move.customer_id);
    if (it != from_route.customer_ids.end())
    {
        from_route.customer_ids.erase(it);
    }

    // 2. Chèn khách hàng vào vị trí tốt nhất trong route đích
    insert_customer_best_position(to_route, move.customer_id, vrp, alpha, beta);

    // 3. Tối ưu hóa cục bộ hai tuyến liên quan
    local_post_optimization(from_route, vrp, alpha, beta);
    local_post_optimization(to_route, vrp, alpha, beta);

    // 4. Đánh giá lại toàn bộ solution
    evaluate_solution(solution, vrp, beta, beta);
}
void TabuSearch::apply_move_11(Solution &solution, int route1, int idx1, int route2, int idx2)
{
    auto &r1 = solution.routes[route1].customer_ids;
    auto &r2 = solution.routes[route2].customer_ids;

    // Đảm bảo chỉ số hợp lệ và không phải depot
    if (idx1 < 1 || idx1 >= r1.size() - 1)
        return;
    if (idx2 < 1 || idx2 >= r2.size() - 1)
        return;
    if (r1[idx1] == 0 || r2[idx2] == 0)
        return;

    std::swap(r1[idx1], r2[idx2]);
    local_post_optimization(solution.routes[route1], vrp, alpha, beta);
    local_post_optimization(solution.routes[route2], vrp, alpha, beta);
    evaluate_solution(solution, vrp, alpha, beta);
}
void TabuSearch::apply_move_2opt_cross(Solution &solution, int route1, int i, int route2, int j)
{
    auto &r1 = solution.routes[route1].customer_ids;
    auto &r2 = solution.routes[route2].customer_ids;

    // Đảm bảo không cắt vào depot
    if (i <= 0 || i >= r1.size() - 1)
        return;
    if (j <= 0 || j >= r2.size() - 1)
        return;

    // Tạo bản sao phần đuôi của mỗi route
    std::vector<int> tail1(r1.begin() + i, r1.end() - 1); // bỏ depot cuối
    std::vector<int> tail2(r2.begin() + j, r2.end() - 1);

    // Xóa phần đuôi khỏi mỗi route (giữ lại depot cuối)
    r1.erase(r1.begin() + i, r1.end() - 1);
    r2.erase(r2.begin() + j, r2.end() - 1);

    // Nối phần đuôi của route kia vào
    r1.insert(r1.end() - 1, tail2.begin(), tail2.end());
    r2.insert(r2.end() - 1, tail1.begin(), tail1.end());

    // Đánh giá lại solution
    evaluate_solution(solution, vrp, alpha, beta);
}
void TabuSearch::apply_move(Solution &solution, const Move &move, int move_index)
{
    if (move_index == 0)
    {
        apply_move_10(solution, move);
    }
    else if (move_index == 1)
    {
        std::cout << "Applying 1-1 move from route " << move.from_route << " to route " << move.to_route << std::endl;
        // Cần truyền thêm vị trí i, j cho swap, bạn có thể mở rộng struct Move để lưu i, j
        apply_move_11(solution, move.from_route, move.i, move.to_route, move.j);
    }
    else if (move_index == 2)
    {
        // Tương tự, cần truyền i, j cho 2-opt cross
        apply_move_2opt_cross(solution, move.from_route, move.i, move.to_route, move.j);
    }
}

int TabuSearch::select_move_index(const std::vector<double> &weights) const
{
    double total_weight = std::accumulate(weights.begin(), weights.end(), 0.0);
    double rnd = ((double)rand() / RAND_MAX) * total_weight;
    double acc = 0.0;
    for (int i = 0; i < weights.size(); ++i)
    {
        acc += weights[i];
        if (rnd <= acc)
        {
            return i;
        }
    }
    return weights.size() - 1; // fallback
}
void TabuSearch::log_tabu_list(int current_iter) const
{
    std::cout << "[Tabu List at iter " << current_iter << "]" << std::endl;
    for (const auto &[key, expire] : tabu_list)
    {
        if (current_iter < expire)
        {
            std::cout << "  " << key << " expires at " << expire << std::endl;
        }
    }
}
void TabuSearch::find_best_move_10(const Solution &current_solution, Solution &best_solution, double &best_delta, Move &best_move, bool &move_found, int iter)
{
    best_delta = std::numeric_limits<double>::max();
    move_found = false;
    for (size_t r1 = 0; r1 < current_solution.routes.size(); ++r1)
    {
        for (size_t i = 1; i < current_solution.routes[r1].customer_ids.size() - 1; ++i)
        {
            int cust = current_solution.routes[r1].customer_ids[i];
            if (recently_moved_customers.count(cust))
                continue;
            for (size_t r2 = 0; r2 < current_solution.routes.size(); ++r2)
            {
                if (r1 == r2)
                    continue;
                for (size_t j = 1; j < current_solution.routes[r2].customer_ids.size(); ++j)
                {
                    Solution neighbor_solution = current_solution;
                    Move move(0, static_cast<int>(r1), static_cast<int>(r2), cust, -1, -1, static_cast<int>(j));
                    apply_move_10(neighbor_solution, move);
                    double neighbor_cost = neighbor_solution.total_cost;
                    double delta = neighbor_cost - current_solution.total_cost;
                    if (is_tabu(move, iter) && neighbor_cost >= best_solution.total_cost)
                        continue;
                    if (delta < best_delta)
                    {
                        best_delta = delta;
                        best_move = move;
                        move_found = true;
                    }
                }
            }
        }
    }
}

void TabuSearch::find_best_move_11(const Solution &current_solution, Solution &best_solution, double &best_delta, Move &best_move, bool &move_found, int iter)
{
    best_delta = std::numeric_limits<double>::max();
    move_found = false;
    for (size_t r1 = 0; r1 < current_solution.routes.size(); ++r1)
    {
        for (size_t i = 1; i < current_solution.routes[r1].customer_ids.size() - 1; ++i)
        {
            for (size_t r2 = r1 + 1; r2 < current_solution.routes.size(); ++r2)
            {
                for (size_t j = 1; j < current_solution.routes[r2].customer_ids.size() - 1; ++j)
                {
                    Solution neighbor_solution = current_solution;
                    apply_move_11(neighbor_solution, r1, i, r2, j);
                    double neighbor_cost = neighbor_solution.total_cost;
                    double delta = neighbor_cost - current_solution.total_cost;
                    Move move(1, static_cast<int>(r1), static_cast<int>(r2),
                              current_solution.routes[r1].customer_ids[i],
                              current_solution.routes[r2].customer_ids[j],
                              static_cast<int>(i), static_cast<int>(j));
                    if (is_tabu(move, iter) && neighbor_cost >= best_solution.total_cost)
                        continue;
                    if (delta < best_delta)
                    {
                        best_delta = delta;
                        best_move = move;
                        move_found = true;
                    }
                }
            }
        }
    }
}

void TabuSearch::find_best_move_2opt_cross(const Solution &current_solution, Solution &best_solution, double &best_delta, Move &best_move, bool &move_found, int iter)
{
    best_delta = std::numeric_limits<double>::max();
    move_found = false;
    for (size_t r1 = 0; r1 < current_solution.routes.size(); ++r1)
    {
        for (size_t r2 = r1 + 1; r2 < current_solution.routes.size(); ++r2)
        {
            for (size_t i = 1; i < current_solution.routes[r1].customer_ids.size() - 1; ++i)
            {
                for (size_t j = 1; j < current_solution.routes[r2].customer_ids.size() - 1; ++j)
                {
                    Solution neighbor_solution = current_solution;
                    apply_move_2opt_cross(neighbor_solution, r1, i, r2, j);
                    double neighbor_cost = neighbor_solution.total_cost;
                    double delta = neighbor_cost - current_solution.total_cost;
                    Move move(2, static_cast<int>(r1), static_cast<int>(r2), -1, -1, static_cast<int>(i), static_cast<int>(j));
                    if (is_tabu(move, iter) && neighbor_cost >= best_solution.total_cost)
                        continue;
                    if (delta < best_delta)
                    {
                        best_delta = delta;
                        best_move = move;
                        move_found = true;
                    }
                }
            }
        }
    }
}
