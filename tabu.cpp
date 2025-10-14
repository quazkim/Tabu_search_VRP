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
TabuSearch::TabuSearch(const VRPInstance &instance, int max_iters)
    : vrp(instance), max_iterations(max_iters), tabu_tenure(tabu_tenure) {
    int n = (int)vrp.customers.size() - 1; // loại depot nếu có
    double k = 0.1;  // ví dụ 10% số khách
    int r = 10;      // biên độ random thêm
    
    tabu_tenure = (int)(k * n) + (rand() % (r + 1));  
    }

Solution TabuSearch::run(const Solution &initial_solution)
{
    double alpha = 0.1;
    double beta = 0.1;
    Solution current_solution = initial_solution;
    Solution best_solution = initial_solution;          // có thể vi phạm
    Solution best_feasible_solution = initial_solution; // chỉ lưu nghiệm hợp lệ

    evaluate_solution(current_solution, vrp, alpha, beta);
    evaluate_solution(best_solution, vrp, alpha, beta);

    if (is_feasible_solution(best_solution, vrp))
    {
        best_feasible_solution = best_solution;
    }
    else
    {
        best_feasible_solution.total_cost = std::numeric_limits<double>::infinity();
    }

    int no_improvement = 0;
    const int max_no_improvement = 30000;
    const int num_moves = 3;
    const double delta1 = 0.5, delta2 = 0.3, delta3 = 0.2, delta4 = 0.5; 
    const double delta = 1; // tốc độ điều chỉnh
    const double alpha_min = 0.1, alpha_max = 100.0;
    const double beta_min = 0.1, beta_max = 100.0;
    std::vector<double> weights(num_moves, 1.0);
    std::vector<double> scores(num_moves, 0.0);
    std::vector<int> used_count(num_moves, 0);
    int segment_length = 100;
    int iter;
    for ( iter = 0; iter < max_iterations; ++iter)
    {
        if (iter % 500 == 0) {
        cout << "Iter " << iter 
         << "  current=" << current_solution.total_cost 
         << "  best=" << best_solution.total_cost 
         << "  feasible=" << best_feasible_solution.total_cost 
         << "  alpha=" << alpha 
         << "  beta=" << beta << endl;
        }

        Move best_move(0, -1, -1, -1, -1, -1, -1);
        double best_delta = std::numeric_limits<double>::max();
        bool move_found = false;
        int move_index = select_move_index(weights);

        // Tìm move tốt nhất
        if (move_index == 0)
            find_best_move_10(current_solution, best_solution, best_delta, best_move, move_found, iter);
        else if (move_index == 1)
            find_best_move_11(current_solution, best_solution, best_delta, best_move, move_found, iter);
        else if (move_index == 2)
            find_best_move_2opt_cross(current_solution, best_solution, best_delta, best_move, move_found, iter);
        if (move_found)
        {
            double previous_cost = current_solution.total_cost; // lưu chi phí trước move
            apply_move(current_solution, best_move, move_index);
            evaluate_solution(current_solution, vrp, alpha, beta);

            // Cập nhật điểm cho adaptive weight
            if (current_solution.total_cost < best_solution.total_cost)
            {
                scores[move_index] += delta1; // move tạo ra best solution mới
            }
            else if (current_solution.total_cost < previous_cost)
            {
                scores[move_index] += delta2; // move cải thiện current solution nhưng không phải best
            }
            else
            {
                scores[move_index] += delta3; // move tệ hơn current solution nhưng vẫn chấp nhận
            }

            used_count[move_index]++; // số lần dùng move

            if (current_solution.total_cost < best_solution.total_cost)
            {
                best_solution = current_solution;
                no_improvement = 0;
            }
            else
            {
                no_improvement++;
            }

            //  Update best_feasible nếu nghiệm hợp lệ và tốt hơn
            if (is_feasible_solution(current_solution, vrp) &&
                current_solution.total_cost < best_feasible_solution.total_cost)
            {
                best_feasible_solution = current_solution;
            }

            add_tabu(best_move, iter);
        }
        else
        {
            no_improvement++;
        }

        if (no_improvement >= max_no_improvement&&
            best_feasible_solution.total_cost < std::numeric_limits<double>::infinity())
            break;

        // Cập nhật weights sau mỗi segment
        if ((iter + 1) % segment_length == 0)
        {
            for (int i = 0; i < num_moves; ++i)
            {
                if (used_count[i] > 0)
                    weights[i] = (1 - delta4) * weights[i] + delta4 * (scores[i] / used_count[i]);
                scores[i] = 0.0;
                used_count[i] = 0;
            }
        }

        // Điều chỉnh alpha, beta
        if (!is_feasible_solution(current_solution, vrp))
        {
            if (violate_capacity(current_solution, vrp))
                alpha = std::min(alpha * (1 + delta), alpha_max);
            else
                alpha = std::max(alpha * (1 - delta), alpha_min);

            if (violate_length(current_solution, vrp))
                beta = std::min(beta * (1 + delta), beta_max);
            else
                beta = std::max(beta * (1 - delta), beta_min);
        }
        else
        {
            alpha = std::max(alpha * (1 - delta), alpha_min);
            beta = std::max(beta * (1 - delta), beta_min);
        }
    }
    last_iter = iter;   // lưu số vòng lặp dừng

     return best_feasible_solution;
    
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

void TabuSearch::apply_move(Solution &solution, const Move &move, int move_index)
{
    if (move_index == 0)
    {
        apply_move_10_with_delta(solution, move, true); // commit thật
    }
    else if (move_index == 1)
    {
        apply_move_11_with_delta(solution, move, true);
    }
    else if (move_index == 2)
    {
        apply_move_2opt_cross_with_delta(solution, move, true);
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
void TabuSearch::find_best_move_10(const Solution &current_solution,
                                   Solution &best_solution,
                                   double &best_delta,
                                   Move &best_move,
                                   bool &move_found,
                                   int iter)
{
    best_delta = std::numeric_limits<double>::max();
    move_found = false;

    for (size_t r1 = 0; r1 < current_solution.routes.size(); ++r1)
    {
        for (size_t i = 0; i < current_solution.routes[r1].customer_ids.size() ; ++i)
        {
            int cust = current_solution.routes[r1].customer_ids[i];
            for (size_t r2 = 0; r2 < current_solution.routes.size(); ++r2)
            {
                if (r1 == r2)
                    continue;

                Move move(0, (int)r1, (int)r2, cust, -1, -1, -1);

                double new_total = apply_move_10_with_delta(
                    const_cast<Solution &>(current_solution),
                    move,
                    false);

                if (!USE_PENALTY && new_total >= 1e9)
                    continue;

                double delta = new_total - current_solution.total_cost;

                if (is_tabu(move, iter) && new_total >= best_solution.total_cost)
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

void TabuSearch::find_best_move_11(const Solution &current_solution,
                                   Solution &best_solution,
                                   double &best_delta,
                                   Move &best_move,
                                   bool &move_found,
                                   int iter)
{
    best_delta = std::numeric_limits<double>::max();
    move_found = false;

    for (size_t r1 = 0; r1 < current_solution.routes.size(); ++r1)
    {
        for (size_t i = 0; i < current_solution.routes[r1].customer_ids.size() ; ++i)
        {
            for (size_t r2 = r1 + 1; r2 < current_solution.routes.size(); ++r2)
            {
                for (size_t j = 0; j < current_solution.routes[r2].customer_ids.size(); ++j)
                {
                    Move move(
                        1,
                        static_cast<int>(r1), static_cast<int>(r2),
                        current_solution.routes[r1].customer_ids[i],
                        current_solution.routes[r2].customer_ids[j],
                        static_cast<int>(i), static_cast<int>(j));

                    // Dùng with_delta để thử move, không commit
                    double new_total = apply_move_11_with_delta(
                        const_cast<Solution &>(current_solution),
                        move,
                        false);

                    // Nếu No Penalty và nghiệm không hợp lệ → bỏ qua
                    if (!USE_PENALTY && new_total >= 1e9)
                        continue;

                    double delta = new_total - current_solution.total_cost;

                    if (is_tabu(move, iter) && new_total >= best_solution.total_cost)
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

void TabuSearch::find_best_move_2opt_cross(const Solution &current_solution,
                                           Solution &best_solution,
                                           double &best_delta,
                                           Move &best_move,
                                           bool &move_found,
                                           int iter)
{
    best_delta = std::numeric_limits<double>::max();
    move_found = false;

    for (size_t r1 = 0; r1 < current_solution.routes.size(); ++r1)
    {
        for (size_t r2 = r1 + 1; r2 < current_solution.routes.size(); ++r2)
        {
            for (size_t i = 0; i < current_solution.routes[r1].customer_ids.size() ; ++i)
            {
                for (size_t j = 0; j < current_solution.routes[r2].customer_ids.size() ; ++j)
                {
                    Move move(
                        2,
                        static_cast<int>(r1), static_cast<int>(r2),
                        -1, -1,
                        static_cast<int>(i), static_cast<int>(j));

                    // Thử move bằng delta evaluation (không commit)
                    double new_total = apply_move_2opt_cross_with_delta(
                        const_cast<Solution &>(current_solution),
                        move,
                        false);

                    // Nếu chạy chế độ hard (no penalty) và nghiệm vi phạm → bỏ qua
                    if (!USE_PENALTY && new_total >= 1e9)
                        continue;

                    double delta = new_total - current_solution.total_cost;

                    if (is_tabu(move, iter) && new_total >= best_solution.total_cost)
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

// Hàm thử move 1-0 (relocate) với delta evaluation
double TabuSearch::apply_move_10_with_delta(Solution &solution,
                                            const Move &move,
                                            bool commit)
{
    auto &from_route = solution.routes[move.from_route];
    auto &to_route = solution.routes[move.to_route];

    double old_cost = from_route.total_cost + to_route.total_cost;

    // Copy tạm
    Route temp_from = from_route;
    Route temp_to = to_route;

    // Xóa khách hàng khỏi route nguồn
    auto it = std::find(temp_from.customer_ids.begin(),
                        temp_from.customer_ids.end(),
                        move.customer_id);
    if (it != temp_from.customer_ids.end())
        temp_from.customer_ids.erase(it);

    // Chèn vào vị trí tốt nhất trong route đích
    insert_customer_best_position(temp_to, move.customer_id, vrp, alpha, beta);

    // Tính lại chi phí
    double new_cost_from = evaluate_route_with_penalty(temp_from, vrp, alpha, beta);
    double new_cost_to = evaluate_route_with_penalty(temp_to, vrp, alpha, beta);

    double new_total = solution.total_cost - old_cost + new_cost_from + new_cost_to;
     local_post_optimization(from_route, vrp, alpha, beta);
     local_post_optimization(to_route, vrp, alpha, beta);

    if (commit)
    {
        from_route = temp_from;
        to_route = temp_to;

        //  Tối ưu cục bộ từng route
        /*local_post_optimization(from_route, vrp, alpha, beta);
        local_post_optimization(to_route, vrp, alpha, beta);*/

        //  Cập nhật lại chi phí chính xác sau tối ưu
        from_route.total_cost = evaluate_route_with_penalty(from_route, vrp, alpha, beta);
        to_route.total_cost = evaluate_route_with_penalty(to_route, vrp, alpha, beta);
        solution.total_cost = solution.total_cost - old_cost + from_route.total_cost + to_route.total_cost;
    }
    return new_total;
}

double TabuSearch::apply_move_11_with_delta(Solution &solution,
                                            const Move &move,
                                            bool commit)
{
    auto &r1 = solution.routes[move.from_route];
    auto &r2 = solution.routes[move.to_route];

    // Kiểm tra chỉ số hợp lệ (không swap depot)
    if (move.i < 1 || move.i >= (int)r1.customer_ids.size() - 1)
        return solution.total_cost;
    if (move.j < 1 || move.j >= (int)r2.customer_ids.size() - 1)
        return solution.total_cost;

    double old_cost = r1.total_cost + r2.total_cost;

    // Copy tạm để thử nghiệm
    Route temp_r1 = r1;
    Route temp_r2 = r2;

    // Hoán đổi khách hàng
    std::swap(temp_r1.customer_ids[move.i], temp_r2.customer_ids[move.j]);
    local_post_optimization(temp_r1, vrp, alpha, beta);
    local_post_optimization(temp_r2, vrp, alpha, beta);
    // Nếu commit thì tối ưu cục bộ 2 route
    if (commit)
    {
        local_post_optimization(temp_r1, vrp, alpha, beta);
        local_post_optimization(temp_r2, vrp, alpha, beta);
    }

    // Tính lại cost cho 2 route
    double new_cost_r1 = evaluate_route_with_penalty(temp_r1, vrp, alpha, beta);
    double new_cost_r2 = evaluate_route_with_penalty(temp_r2, vrp, alpha, beta);

    double new_total = solution.total_cost - old_cost + new_cost_r1 + new_cost_r2;

    // Nếu commit thì cập nhật solution
    if (commit)
    {
        r1 = temp_r1;
        r2 = temp_r2;
        r1.total_cost = new_cost_r1;
        r2.total_cost = new_cost_r2;
        solution.total_cost = new_total;
    }

    return new_total;
}

double TabuSearch::apply_move_2opt_cross_with_delta(Solution &solution,
                                                    const Move &move,
                                                    bool commit)
{
    auto &r1 = solution.routes[move.from_route];
    auto &r2 = solution.routes[move.to_route];

    // Không cắt depot
    if (move.i <= 0 || move.i >= (int)r1.customer_ids.size() - 1)
        return solution.total_cost;
    if (move.j <= 0 || move.j >= (int)r2.customer_ids.size() - 1)
        return solution.total_cost;

    double old_cost = r1.total_cost + r2.total_cost;

    Route temp_r1 = r1;
    Route temp_r2 = r2;

    // Cắt đuôi từ i và j
    std::vector<int> tail1(temp_r1.customer_ids.begin() + move.i, temp_r1.customer_ids.end() - 1);
    std::vector<int> tail2(temp_r2.customer_ids.begin() + move.j, temp_r2.customer_ids.end() - 1);

    temp_r1.customer_ids.erase(temp_r1.customer_ids.begin() + move.i, temp_r1.customer_ids.end() - 1);
    temp_r2.customer_ids.erase(temp_r2.customer_ids.begin() + move.j, temp_r2.customer_ids.end() - 1);

    // Nối chéo
    temp_r1.customer_ids.insert(temp_r1.customer_ids.end() - 1, tail2.begin(), tail2.end());
    temp_r2.customer_ids.insert(temp_r2.customer_ids.end() - 1, tail1.begin(), tail1.end());

    double new_cost_r1 = evaluate_route_with_penalty(temp_r1, vrp, alpha, beta);
    double new_cost_r2 = evaluate_route_with_penalty(temp_r2, vrp, alpha, beta);

    double new_total = solution.total_cost - old_cost + new_cost_r1 + new_cost_r2;
    local_post_optimization(r1, vrp, alpha, beta);
    local_post_optimization(r2, vrp, alpha, beta);

    if (commit)
    {
        r1 = temp_r1;
        r2 = temp_r2;

        // Gọi tối ưu cục bộ để cải thiện (giống bản gốc)
        /*local_post_optimization(r1, vrp, alpha, beta);
        local_post_optimization(r2, vrp, alpha, beta);*/

        // Cập nhật chi phí mới
        r1.total_cost = evaluate_route_with_penalty(r1, vrp, alpha, beta);
        r2.total_cost = evaluate_route_with_penalty(r2, vrp, alpha, beta);
        solution.total_cost = solution.total_cost - old_cost + r1.total_cost + r2.total_cost;
    }

    return new_total;
}
