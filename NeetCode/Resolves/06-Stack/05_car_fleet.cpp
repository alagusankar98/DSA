int carFleet(int target, const std::vector<int>& position, const std::vector<int>& speed) {
    using PositionTimeRemainingPair = std::pair<int, double>;
    const int n = static_cast<int>(position.size());
    std::vector<PositionTimeRemainingPair> timeToTargetVector;
    timeToTargetVector.reserve(n);

    for(int i = 0; i < n; i++) {
        double timeToTarget = static_cast<double>(target - position[i]) / speed[i];
        timeToTargetVector.emplace_back(position[i], timeToTarget);
    }

    std::sort(timeToTargetVector.begin(), timeToTargetVector.end(), std::greater<PositionTimeRemainingPair>());
    double prevBottleNeckTime = 0;

    int fleetCount = 0;
    for(int i = 0; i < n; i++) {
        if(timeToTargetVector[i].second > prevBottleNeckTime) {
            prevBottleNeckTime = timeToTargetVector[i].second;
            fleetCount++;
        }
    }
    return fleetCount;
}