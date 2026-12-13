int findMin(const std::vector<int>& nums) {
    if(nums.empty()) return -1;

    const int n = static_cast<int>(nums.size());
    int left = 0;
    int right = n - 1;
    const int lastElement = nums[n - 1];
    // Variant (val <= lastElement)
    // [3, 4, 5, 1, 2] -> Applied variant -> [F, F, F, T, T]
    // Variant true -> Move Search space to left -> Update right
    // Variant false -> Move search space to right -> Update left
    // right settles on last value to make variant false
    // left settles on first value to make variant true

    while(left <= right) {
        const int mid = left + (right - left) / 2;
        if(nums[mid] <= lastElement) {
            right = mid - 1;
        } else {
            left = mid + 1;
        }
    }

    // First value that makes variant true
    return nums[left];
}