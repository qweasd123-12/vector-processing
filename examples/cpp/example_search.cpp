#include <iostream>
#include <vector>
#include <queue>
#include <string>
#include <algorithm>

#include "../../hnswlib/hnswlib.h"
// Use IOManager in build-cpp/Release/data/deep1m to load deep1m dataset
#include "../../build-cpp/Release/data/deep1m/iomanager.hpp"

int main() {
    // 1. Load deep1m data: base, query, gt
    const std::string base_path  = "data/deep1m/deep1m_base.fvecs";
    const std::string query_path = "data/deep1m/deep1m_query.fvecs";
    const std::string gt_path    = "data/deep1m/deep1m_gt.ivecs";

    size_t nb = 0, dim_base = 0;
    float* base = IOManager::loadfvecs(base_path, nb, dim_base);
    if (!base) {
        std::cerr << "Failed to load base: " << base_path << std::endl;
        return 1;
    }
    std::cout << "Base: " << nb << " vectors, dim = " << dim_base << std::endl;

    size_t nq = 0, dim_query = 0;
    float* query = IOManager::loadfvecs(query_path, nq, dim_query);
    if (!query) {
        std::cerr << "Failed to load query: " << query_path << std::endl;
        delete[] base;
        return 1;
    }
    std::cout << "Query: " << nq << " vectors, dim = " << dim_query << std::endl;

    if (dim_base != dim_query) {
        std::cerr << "base and query dims mismatch: " << dim_base << " vs " << dim_query << std::endl;
        delete[] base;
        delete[] query;
        return 1;
    }

    auto gt = IOManager::loadivecs(gt_path);
    if (gt.empty()) {
        std::cerr << "Failed to load gt: " << gt_path << std::endl;
        delete[] base;
        delete[] query;
        return 1;
    }
    if (gt.size() != nq) {
        std::cerr << "gt rows (" << gt.size() << ") != query count (" << nq << "), please check dataset." << std::endl;
    }
    std::cout << "GT rows: " << gt.size() << std::endl;

    int dim = static_cast<int>(dim_base);

    // 2. Initialize HNSW index
    int M = 16;                 // Number of neighbors
    int ef_construction = 200;  // Construction ef

    hnswlib::L2Space space(dim);
    hnswlib::HierarchicalNSW<float>* alg_hnsw =
        new hnswlib::HierarchicalNSW<float>(&space, static_cast<size_t>(nb), M, ef_construction);

    // 3. Add base vectors to index
    std::cout << "Building index..." << std::endl;
    for (size_t i = 0; i < nb; i++) {
        alg_hnsw->addPoint(base + i * dim, i);
    }
    std::cout << "Index built." << std::endl;

    // Set ef for search (higher = better recall, slower)
    int ef_search = 100;
    alg_hnsw->ef_ = ef_search;

    // 4. Use deep1m_query for search and evaluate recall@10 with deep1m_gt
    size_t K = 10;
    if (!gt.empty()) {
        K = std::min(K, gt[0].size());
    }

    std::cout << "Start searching and evaluating recall@" << K << " ..." << std::endl;

    size_t total = std::min(nq, gt.size());
    size_t hit = 0;

    for (size_t qi = 0; qi < total; qi++) {
        std::priority_queue<std::pair<float, hnswlib::labeltype>> result =
            alg_hnsw->searchKnn(query + qi * dim, static_cast<int>(K));

        // Collect top-K results
        std::vector<hnswlib::labeltype> found;
        found.reserve(K);
        while (!result.empty()) {
            found.push_back(result.top().second);
            result.pop();
        }
        std::reverse(found.begin(), found.end());

        // First K ground-truth neighbors
        const auto& gt_row = gt[qi];
        size_t cur_K = std::min(K, gt_row.size());

        for (size_t i = 0; i < cur_K && i < found.size(); i++) {
            if (std::find(gt_row.begin(), gt_row.begin() + cur_K, static_cast<size_t>(found[i])) !=
                gt_row.begin() + cur_K) {
                hit++;
            }
        }
    }

    double recall_at_k = 0.0;
    if (total > 0 && K > 0) {
        recall_at_k = static_cast<double>(hit) / (static_cast<double>(total) * static_cast<double>(K));
    }

    std::cout << "deep1m 上的平均 recall@" << K << " = " << recall_at_k << std::endl;

    // 5. 清理资源
    delete[] base;
    delete[] query;
    delete alg_hnsw;

    return 0;
}
