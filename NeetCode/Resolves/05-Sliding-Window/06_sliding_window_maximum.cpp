std::vector<int> maxSlidingWindow(const std::vector<int>& nums, int k) {
    const int n = static_cast<int>(nums.size());
    const int kWindowLength = (n - k + 1);
    std::vector<int> resultVector;
    resultVector.reserve(kWindowLength);
    
    // front has the max Idx
    std::deque<int> maxQueue;

    for(int right = 0; right < n; right++) {
        const int left = (right - k + 1);

        // Clear expired max indices before anything else
        if(!maxQueue.empty() && maxQueue.front() < left) maxQueue.pop_front();

        // Clear weaker indices from back before inserting new element
        // >= so that it culls older duplicates as well
        while(!maxQueue.empty() && nums[right] >= nums[maxQueue.back()]) maxQueue.pop_back();

        maxQueue.push_back(right);

        if(left >= 0) resultVector.push_back(nums[maxQueue.front()]);
    }
    return resultVector;
}