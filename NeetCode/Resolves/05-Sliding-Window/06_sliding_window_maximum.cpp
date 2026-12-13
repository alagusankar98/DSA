std::vector<int> maxSlidingWindow(const std::vector<int>& nums, int k) {
    const int n = static_cast<int>(nums.size());
    const int numWindows = (n - k + 1);
    std::vector<int> resultVector;
    resultVector.reserve(numWindows);

    std::deque<int> maxQueue;

    for(int i = 0; i < n; i++) {
        const int lastValidIdx = (i - k) + 1;

        // Cull smaller elements before storing current element at front
        while(!maxQueue.empty() && (nums[i] >= nums[maxQueue.back()])) maxQueue.pop_back();

        maxQueue.push_back(i);

        // Cull expired indices (if works here because only one index expires every iteration)
        if(!maxQueue.empty() && maxQueue.front() < lastValidIdx) maxQueue.pop_front();


        if(lastValidIdx >= 0) resultVector.push_back(nums[maxQueue.front()]);
    }

    return resultVector;
}