int search(const std::vector<int>& nums, int target) {
    const int n = static_cast<int>(nums.size());
    int left = 0;
    int right = n - 1;

    while(left <= right) {
        const int mid = left + (right - left) / 2;

        if(nums[mid] == target) return mid;

        if(nums[left] <= nums[mid]) {
            // Left half is sorted

            // Check if target is in left half
            if(nums[left] <= target && target <= nums[mid]) {
                // Keep search in left half
                right = mid - 1;
            } else {
                left = mid + 1;
            }
        } else {
            // Right half is sorted

            // Check if target is in right half
            if(nums[mid] <= target && target <= nums[right]) {
                // Keep search in right half
                left = mid + 1;
            } else {
                right = mid - 1;
            }
        }
    }
    return -1;
}