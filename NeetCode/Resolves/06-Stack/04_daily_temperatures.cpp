std::vector<int> dailyTemperatures(const std::vector<int>& temperatures) {
    const int n = static_cast<int>(temperatures.size());
    using valIdxPair = std::pair<int, int>;
    std::vector<valIdxPair> temperatureStack;
    temperatureStack.reserve(n);

    std::vector<int> resultVector(n, 0);

    for(int i = 0; i < n; i++) {
        while(!temperatureStack.empty() && temperatures[i] > temperatureStack.back().first) {
            const auto [_, oldIdx] = temperatureStack.back(); temperatureStack.pop_back();
            resultVector[oldIdx] = (i - oldIdx);
        }
        temperatureStack.emplace_back(temperatures[i], i);
    }

    // while(!temperatureStack.empty()) {
    //     const auto [_, oldIdx] = temperatureStack.back(); temperatureStack.pop_back();
    //     resultVector[oldIdx] = 0;
    // }

    return resultVector;
}