int findMin(const std::vector<int>& nums) {
    const int n = static_cast<int>(nums.size());
    int left = 0;
    int right = n - 1;

    while(left <= right) {
        if(nums[left] <= nums[right]) {
            // [left .... right] is sorted
            return nums[left];
        }

        const int mid = left + (right - left) / 2;

        if(nums[mid] <= nums[right]) {
            // Right half is sorted, safe to discard
            right = mid; // Don't discard mid yet
        } else {
            left = mid + 1;
        }
    }

    return -1;
}