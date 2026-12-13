int minEatingSpeed(const std::vector<int>& piles, int h) {
    int maxElement = 0;
    for(const int pile : piles) {
        maxElement = std::max(maxElement, pile);
    }

    int left = 1;
    int right = maxElement;
    while(left <= right) {
        const int k = left + (right - left) / 2;
        int64_t totalHours = 0;
        for(const int pile : piles) {
            totalHours += (static_cast<int64_t>(pile + k - 1) / k);
        }

        if(totalHours <= h) {
            right = k - 1;
        } else {
            left = k + 1;
        }
    }

    // First value that makes (totalHours <= h) true
    return left;
}