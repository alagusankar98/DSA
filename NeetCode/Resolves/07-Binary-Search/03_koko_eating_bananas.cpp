int minEatingSpeed(const std::vector<int>& piles, int h) {
    int left = 1; // Can't eat 0 bananas to clear pile
    int right = 0;
    for(const int num : piles) {
        right = std::max(right, num);
    }

    while(left <= right) {
        const int mid = left + (right - left) / 2;

        int64_t totalHours = 0;
        for(const int pile : piles) {
            totalHours += ((pile + mid - 1) / mid);
        }

        if(totalHours > h) {
            // Eating too slow, Speed up
            left = mid + 1;
        } else {
            // Eating on pace or too fast
            right = mid - 1;
        }
    }
    // left -> First value to have (totalHours <= h)
    // right -> Last value to have (totalHours > h)
    return left;
}