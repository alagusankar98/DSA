int findDuplicate(const std::vector<int>& nums) {
    if(nums.empty()) return -1;
    int slow = 0;
    int fast = 0;

    while(true) {
        slow = nums[slow];
        fast = nums[nums[fast]];
        if(slow == fast) break; // Collision happened somewhere within cycle
    }

    slow = 0; // Start one of the nodes from init node again
    while(slow != fast) {
        slow = nums[slow];
        fast = nums[fast];
    }

    return slow;
}