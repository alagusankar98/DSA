std::vector<int> maxSlidingWindow(std::vector<int>& nums, int k) {
    const int n = static_cast<int>(nums.size());
    const int numberOfWindows = (n - k + 1);
    std::deque<int> maxStack;
    // maxStack.reserve(k);

    std::vector<int> resultVector;
    resultVector.reserve(numberOfWindows);

    for(int i = 0; i < n; i++) {
        const int lastValidIdx = (i - k + 1);

        // Cull invalid maximums before insertion
        while(!maxStack.empty() && (nums[i] >= nums[maxStack.back()])) maxStack.pop_back();
        maxStack.push_back(i);

        if(!maxStack.empty() && (maxStack.front() < lastValidIdx)) maxStack.pop_front();

        if(lastValidIdx >= 0) resultVector.push_back(nums[maxStack.front()]);
    }
    return resultVector;
}