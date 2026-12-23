int distanceFromOrigin(const std::vector<int>& point) {
    assert(point.size() == 2);
    return (point[0] * point[0]) + (point[1] * point[1]);
}
std::vector<std::vector<int>> kClosest(const std::vector<std::vector<int>>& points, int k) {
    using DistanceVectorPair = std::pair<int, std::vector<int>>;

    auto DistanceCompareLess = [&](const DistanceVectorPair& a, const DistanceVectorPair& b) {
        return a.first < b.first;
    };

    std::vector<DistanceVectorPair> vec;
    vec.reserve(k);
    std::priority_queue<DistanceVectorPair, std::vector<DistanceVectorPair>, decltype(DistanceCompareLess)> maxHeap(DistanceCompareLess, std::move(vec));

    for(const auto& point : points) {
        int currentDistance = distanceFromOrigin(point);
        if(maxHeap.size() < static_cast<std::size_t>(k)) {
            maxHeap.emplace(currentDistance, point);
        } else if(currentDistance < maxHeap.top().first) {
            maxHeap.pop();
            maxHeap.emplace(currentDistance, point);
        }
    }

    std::vector<std::vector<int>> resultVector;
    resultVector.reserve(k);

    while(!maxHeap.empty()) {
        resultVector.push_back(std::move(maxHeap.top().second));
        maxHeap.pop();
    }
    return resultVector;
}