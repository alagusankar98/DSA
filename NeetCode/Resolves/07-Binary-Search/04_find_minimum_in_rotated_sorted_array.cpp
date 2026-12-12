int findMin(const std::vector<int>& nums) {
    const int n = static_cast<int>(nums.size());
    int left = 0;
    int right = n - 1;
    int target = nums[n - 1];

    while(left <= right) {
        const int mid = left + (right - left) / 2;

        if(nums[mid] > target) {
            left = mid + 1;
        } else {
            right = mid - 1;
        }
    }

    return nums[left];
}