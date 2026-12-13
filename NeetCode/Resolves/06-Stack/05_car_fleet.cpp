int carFleet(int target, const std::vector<int>& position, const std::vector<int>& speed) {
    const int n = static_cast<int>(position.size());
    using PositionTimeRemainingPair = std::pair<int, double>;
    std::vector<PositionTimeRemainingPair> timeRemainingVector;
    timeRemainingVector.reserve(n);

    for(int i = 0; i < n; i++) {
        const double timeRemaining = static_cast<double>(target - position[i]) / speed[i];
        timeRemainingVector.emplace_back(position[i], timeRemaining);
    }

    // Sort by position (Descending order -> Car in front first)
    std::sort(timeRemainingVector.begin(), timeRemainingVector.end(), std::greater<PositionTimeRemainingPair>());
    double minRemainingTime = 0;
    int fleetCount = 0;
    for(int i = 0; i < n; i++) {
        if(minRemainingTime < timeRemainingVector[i].second) {
            minRemainingTime = timeRemainingVector[i].second;
            fleetCount++;
        }
    }
    return fleetCount;
}