int findMin(const std::vector<int>& nums) {
    const int n = static_cast<int>(nums.size());
    int left = 0;
    int right = n - 1;

    while(left <= right) {
        if(nums[left] <= nums[right]) {
            // [left ... right] is sorted in ascending order
            // left is the index for minimum element
            return nums[left];
        }

        const int mid = left + (right - left) / 2;

        if(nums[left] <= nums[mid]) {
            // Left half is already sorted
            left = mid + 1;
        } else {
            right = mid;
        }
    }

    return -1;
}