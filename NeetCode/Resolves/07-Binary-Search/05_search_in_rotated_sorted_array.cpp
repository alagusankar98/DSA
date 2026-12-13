int search(const std::vector<int>& nums, int target) {
    if(nums.empty()) return -1;
    const int n = static_cast<int>(nums.size());
    int left = 0;
    int right = n - 1;
    const int lastElement = nums[n - 1];
    // Variant: (current <= lastElement)
    // [4, 5, 6, 0, 1, 2] -> [F, F, F, T, T, T]
    // True variant -> Move search space to left -> Update right
    // False variant -> Move right
    // left converges to first value that makes criterion true
    // right converges to last value that makes criterion false

    while(left <= right) {
        const int mid = left + (right - left) / 2;

        if(nums[mid] <= lastElement) {
            right = mid - 1;
        } else {
            left = mid + 1;
        }
    }

    const int arrayBegin = left;
    int rotatedLeft = (left - arrayBegin + n) % n;
    int rotatedRight = (right - arrayBegin + n) % n;
    while(rotatedLeft <= rotatedRight) {
        const int mid = rotatedLeft + (rotatedRight - rotatedLeft) / 2;
        const int currentNum = nums[(mid + arrayBegin) % n];

        if(currentNum == target) {
            return (mid + arrayBegin) % n;
        } else if(currentNum < target) {
            rotatedLeft = mid + 1;
        } else {
            rotatedRight = mid - 1;
        }
    }
    return -1;
}