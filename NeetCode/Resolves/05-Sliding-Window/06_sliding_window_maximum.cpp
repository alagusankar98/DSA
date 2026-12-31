std::vector<int> maxSlidingWindow(const std::vector<int>& nums, int k) {
    const int n = static_cast<int>(nums.size());
    const int numberOfWindows = (n - k + 1);
    std::vector<int> resultVector;
    resultVector.reserve(numberOfWindows);

    std::deque<int> maxQueue;
    
    for(int i = 0; i < n; i++) {
        // Cull minimum elements at back before insertion
        while(!maxQueue.empty() && nums[i] >= nums[maxQueue.back()]) maxQueue.pop_back();
        maxQueue.push_back(i);

        // Check front element for expiry before access
        const int lastValidIdx = (i - k + 1);
        if(maxQueue.front() < lastValidIdx) maxQueue.pop_front(); 

        if(lastValidIdx >= 0) resultVector.push_back(nums[maxQueue.front()]);
    }
    return resultVector;
}