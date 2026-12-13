std::vector<int> dailyTemperatures(const std::vector<int>& temperatures) {
    const int n = static_cast<int>(temperatures.size());
    std::vector<int> resultVector(n);

    std::vector<int> temperatureStack;
    temperatureStack.reserve(n);

    for(int i = 0; i < n; i++) {
        const int currentTemperature = temperatures[i];
        while(!temperatureStack.empty() && currentTemperature > temperatures[temperatureStack.back()]) {
            const int old_idx = temperatureStack.back();
            resultVector[old_idx] = i - old_idx;
            temperatureStack.pop_back();
        }
        temperatureStack.push_back(i);
    }
    return resultVector;
}