int findDuplicate(const std::vector<int>& nums) {
    if(nums.empty()) return -1;
    int slow = 0;
    int fast = 0;

    while(true) {
        slow = nums[slow];
        fast = nums[nums[fast]];
        if(slow == fast) break;
    }

    slow = 0;
    while(slow != fast) {
        slow = nums[slow];
        fast = nums[fast];
    }

    return slow;
}