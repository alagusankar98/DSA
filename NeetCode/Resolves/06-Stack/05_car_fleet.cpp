int carFleet(int target, const std::vector<int>& position, const std::vector<int>& speed) {
    const int n = static_cast<int>(position.size());
    using PositionTimeRemainingPair = std::pair<int, double>;
    std::vector<PositionTimeRemainingPair> timeRemainingVector;
    timeRemainingVector.reserve(n);
    for(int i = 0; i < n; i++) {
        double remainingTimeToTarget = (static_cast<double>(target - position[i]) / speed[i]);
        timeRemainingVector.emplace_back(position[i], remainingTimeToTarget);
    }

    std::sort(timeRemainingVector.begin(), timeRemainingVector.end(), std::greater<PositionTimeRemainingPair>());
    
    int fleetCount = 0;
    double frontCarRemTime = 0; //std::numeric_limits<double>::lowest();
    for(int i = 0; i < n; i++) {
        const double currentRemainingTime = timeRemainingVector[i].second;
        if(currentRemainingTime > frontCarRemTime) {
            fleetCount++;
            frontCarRemTime = currentRemainingTime;
        }
    }
    return fleetCount;
}