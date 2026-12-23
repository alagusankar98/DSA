int lastStoneWeight(const std::vector<int>& stones) {
    std::priority_queue<int, std::vector<int>, std::less<int>> maxHeap(stones.begin(), stones.end());

    while(maxHeap.size() > 1) {
        int y = maxHeap.top(); maxHeap.pop(); // Larger stone
        int x = maxHeap.top(); maxHeap.pop();

        if(x != y) maxHeap.emplace(y - x);
    }

    return maxHeap.empty() ? 0 : maxHeap.top();
}