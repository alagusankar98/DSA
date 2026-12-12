int64_t eatBananasAtKSpeed(const std::vector<int>& piles, int k) {
    int64_t totalHours = 0;
    for(const int bananas : piles) {
        totalHours += static_cast<int64_t>((bananas + k - 1) / k);
    }
    return totalHours;
}
int minEatingSpeed(const std::vector<int>& piles, int h) {
    int maxElement = std::numeric_limits<int>::min();
    for(const int element : piles) {
        if(maxElement < element) {
            maxElement = element;
        }
    }

    int left = 1;
    int right = maxElement;

    while(left <= right) {
        const int mid = left + (right - left) / 2;
        const int64_t currentFinish = eatBananasAtKSpeed(piles, mid);

        if(currentFinish <= h) {
            // Koko finished very fast
            right = mid - 1;
        } else {
            left = mid + 1;
        }
    }
    // left points speed which takes Koko slightly faster than h
    // right points speed which takes Koko slightly slower than h
    return left;
}