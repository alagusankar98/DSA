int carFleet(int target, const std::vector<int>& position, const std::vector<int>& speed) {
    using PositionTimeRemainingPair = std::pair<int, double>;
    std::vector<PositionTimeRemainingPair> timeRemainingVector;
    timeRemainingVector.reserve(position.size());
    for(std::size_t i = 0; i < position.size(); i++) {
        double timeRemaining = static_cast<double>(target - position[i]) / speed[i];
        timeRemainingVector.emplace_back(position[i], timeRemaining);
    }

    std::sort(timeRemainingVector.begin(), timeRemainingVector.end(), std::greater<PositionTimeRemainingPair>());
    int fleetCount = 0;
    double carAheadTimeRemaining = 0;
    for(const auto& [_, currentTimeRemaining] : timeRemainingVector) {
        if(currentTimeRemaining > carAheadTimeRemaining) {
            carAheadTimeRemaining = currentTimeRemaining;
            fleetCount++;
        }
    }
    return fleetCount;
}