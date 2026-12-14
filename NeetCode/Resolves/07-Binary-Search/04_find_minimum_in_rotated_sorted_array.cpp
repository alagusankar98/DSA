int findMin(const std::vector<int>& nums) {
    // Constraint: (current > lastElement)
    // [3,4,5,1,2] -> [T, T, T, F, F]
    // [11,13,15,17] -> [F, F, F, F, F] -> Constraint wasted

    // Constraint: (current <= lastElement)
    // [3,4,5,1,2] -> [F, F, F, T, T]
    // [11,13,15,17] -> [T, T, T, T, T] -> Constraint wasted

    // Constraint: (current >= lastElement)
    // [3,4,5,1,2] -> [T, T, T, F, T] -> Constraint wasted
    // [11,13,15,17] -> [F, F, F, F, T]

    // Constraint: (current < lastElement)
    // [3,4,5,1,2] -> [F, F, F, T, F] -> Constraint wasted
    // [11,13,15,17] -> [T, T, T, T, F]

    // Constraint: (current > lastElement)
    // [3,4,5,1,2] -> [T, T, T, F, F]
    // Constraint True : Move right : Update left
    // Constraint False : Move left : Update right
    // left -> first element that makes constraint false 
    // right -> last element that makes constraint true
    // Needed: first element that makes constraint false (left)
    const int n = static_cast<int>(nums.size());
    if(n == 0) return -1;

    int left = 0;
    int right = n - 1;
    const int lastElement = nums[n - 1];

    while(left <= right) {
        const int mid = left + (right - left) / 2;

        if(nums[mid] > lastElement) {
            left = mid + 1;
        } else {
            right = mid - 1;
        }
    }

    return nums[left];
}