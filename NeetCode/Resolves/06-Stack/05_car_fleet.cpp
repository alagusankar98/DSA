int carFleet(int target, const std::vector<int>& position, const std::vector<int>& speed) {
    const int n = static_cast<int>(position.size());
    using PositionTimeRemainingPair = std::pair<int, double>;
    std::vector<PositionTimeRemainingPair> timeRemainingVector;
    timeRemainingVector.reserve(n);

    for(int i = 0; i < n; i++) {
        double timeToTarget = static_cast<double>(target - position[i]) / speed[i];
        timeRemainingVector.emplace_back(position[i], timeToTarget);
    }

    std::sort(timeRemainingVector.begin(), timeRemainingVector.end(), std::greater<PositionTimeRemainingPair>());

    int fleetCount = 0;
    double carAheadTimeRemaining = 0;
    for(int i = 0; i < n; i++) {
        const double currentTimeRemaining = timeRemainingVector[i].second;
        if(currentTimeRemaining > carAheadTimeRemaining) {
            fleetCount++;
            carAheadTimeRemaining = currentTimeRemaining;
        }
    }
    return fleetCount;
}