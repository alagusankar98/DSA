int minEatingSpeed(const std::vector<int>& piles, int h) {
    int maxElement = 0;
    for(const int pile : piles) {
        maxElement = std::max(maxElement, pile);
    }

    int left = 1;
    int right = maxElement;

    while(left <= right) {
        const int currentSpeed = left + (right - left) / 2;
        int64_t totalHours = 0;
        for(const int pile : piles) {
            totalHours += ((pile + currentSpeed - 1) / currentSpeed);
        }

        if(totalHours > h) {
            // Koko eats too slow
            left = currentSpeed + 1;
        } else {
            // Koko eats too fast
            right = currentSpeed - 1;
        }
    }

    // [1, 2, 3, 5], Target = 4
    // Variant: (total > 4)
    // [F, F, F, T]

    // Last speed where Koko eats faster
    return left;
}