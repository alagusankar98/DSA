int leastInterval(const std::vector<char>& tasks, int n) {
    std::array<uint16_t, 26> frequencyArray{};
    for(const unsigned char task : tasks) {
        assert(std::isupper(task));
        frequencyArray[task - 'A']++;
    }

    std::vector<int> vec;
    vec.reserve(frequencyArray.size());
    std::priority_queue<int, std::vector<int>, std::less<int>> maxHeap(std::less<int>{}, std::move(vec));

    for(int i = 0; i < 26; i++) {
        if(frequencyArray[i] > 0) maxHeap.emplace(frequencyArray[i]);
    }

    int taskCount = 0;
    std::vector<int> waitVector;
    waitVector.reserve(maxHeap.size());
    while(!maxHeap.empty()) {
        const int prevSize = static_cast<int>(maxHeap.size());
        for(int i = 0; !maxHeap.empty() && i <= n; i++) {
            const int currentFrequency = maxHeap.top(); maxHeap.pop();
            if(currentFrequency != 1) waitVector.push_back(currentFrequency - 1);
        }

        // Transfer back to heap
        while(!waitVector.empty()) {
            maxHeap.emplace(waitVector.back());
            waitVector.pop_back();
        }

        taskCount += (maxHeap.empty() ? prevSize : n + 1);
    }
    return taskCount;
}

// int leastInterval(const std::vector<char>& tasks, int n) {
//     int maxFrequency = 0;
//     std::array<int, 26> frequencyArray{};
//     for(const unsigned char task : tasks) {
//         assert(std::isupper(task));
//         const int charIdx = task - 'A';
//         maxFrequency = std::max(maxFrequency, ++frequencyArray[charIdx]);
//     }

//     int totalTasks = static_cast<int>(tasks.size());
//     int numberOfMaxFrequencyTasks = 0; // Tasks that will reach the last round of scheduling

//     for(int i = 0; i < 26; i++) {
//         if(frequencyArray[i] == maxFrequency) numberOfMaxFrequencyTasks++;
//     }

//     // If number of tasks is more compared to frame size (n + 1), nothing idles and then each task runs after other (totalTasks)
//     // If number of tasks is lesser than frame size (n + 1), then
//     // Regardless of how many tasks, highest frequency task can run only once every (n + 1) frames
//     // (n + 1) * maxFrequency seems like normal answer. But in the very last frame,
//     // taskCount can stop after executing just remaining task instead of full (n + 1) frame
//     // At the very last frame, How many tasks remain?
//     // Ideally only the maxFrequency task which can be more than 1 (numberOfMaxFrequencyTasks)
//     // So (n + 1) * (maxFrequency - 1) for normal count plus last frame count (numberOfMaxFrequencyTasks)
//     return std::max(totalTasks, ((n + 1) * (maxFrequency - 1) + numberOfMaxFrequencyTasks));
// }