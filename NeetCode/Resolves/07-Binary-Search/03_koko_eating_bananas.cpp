int minEatingSpeed(const std::vector<int>& piles, int h) {
    const int n = static_cast<int>(piles.size());
    int left = 1;
    int right = 0;
    for(const int num : piles) {
        right = std::max(num, right);
    }

    while(left <= right) {
        const int mid = left + (right - left) / 2;

        int64_t totalHours = 0;
        for(const int num : piles) {
            totalHours += ((num + mid - 1) / mid);
        }

        if(totalHours <= h) {
            // Koko eating fast enough (Slow down)
            right = mid - 1;
        } else {
            left = mid + 1;
        }
    }
    // Last value that made (totalHours <= h) true
    return left;
}