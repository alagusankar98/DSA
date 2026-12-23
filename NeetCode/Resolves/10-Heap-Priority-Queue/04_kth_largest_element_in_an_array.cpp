int findKthLargest(const std::vector<int>& nums, int k) {
    std::vector<int> vec;
    vec.reserve(k);
    std::priority_queue<int, std::vector<int>, std::greater<int>> minHeap(std::greater<int>{}, std::move(vec));

    for(const int num : nums) {
        if(minHeap.size() < static_cast<std::size_t>(k)) {
            minHeap.emplace(num);
        } else if (num >= minHeap.top()) {
            minHeap.pop();
            minHeap.emplace(num);
        }
    }

    return minHeap.empty() ? -1 : minHeap.top();
}