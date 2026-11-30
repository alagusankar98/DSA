int findDuplicate(const std::vector<int>& nums) {
    int slow = 0;
    int fast = slow;

    while(true) {
        // slow walks 'm' nodes and fast walks '2*m' nodes before collision
        slow = nums[slow];
        fast = nums[nums[fast]];
        if(slow == fast) break;
    }

    slow = 0; // To ensure a gap of 'm' nodes between fast and slow

    // slow tries to walk same 'm' nodes from init node
    // fast starts from mth node and tries to walk 'm' nodes
    // First collision between two is the cycle's start
    while(slow != fast) {
        slow = nums[slow];
        fast = nums[fast];
    }

    return slow;
}