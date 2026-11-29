int findDuplicate(const std::vector<int>& nums) {
    int slow = 0;
    int fast = slow;
    while(true) {
        slow = nums[slow];
        fast = nums[nums[fast]];
        if(slow == fast) break;
    }

    slow = 0;
    while(fast != slow) {
        slow = nums[slow];
        fast = nums[fast];
    }

    return slow;
}