int search(const std::vector<int>& nums, int target) {
    const int n = static_cast<int>(nums.size());
    int left = 0;
    int right = n - 1;

    while(left <= right) {
        const int mid = left + (right - left) / 2;

        if(nums[mid] == target) {
            return mid;
        } else if (nums[left] <= nums[mid]) {
            // Left half is perfectly sorted

            // Check if target is in left half
            if(nums[left] <= target && nums[mid] > target) {
                // Keep search to left half
                right = mid - 1;
            } else {
                // Target does not exist in left half, move to right
                left = mid + 1;
            }
        } else {
            // Right half is perfectly sorted

            // Check if target is in right half
            if(nums[mid] < target && nums[right] >= target) {
                // Keep search to right half
                left = mid + 1;
            } else {
                right = mid - 1;
            }
        }
    }
    return -1;
}

// int search(const std::vector<int>& nums, int target) {
//     const int n = static_cast<int>(nums.size());
//     int left = 0;
//     int right = n - 1;

//     while(left <= right) {
//         const int mid = left + (right - left) / 2;

//         if(nums[mid] == target) {
//             return mid;
//         } else if (nums[left] > nums[mid]) {
//             // Left half is perfectly sorted

//             // Check if target is in left half
//             if(nums[left] >= target && target < nums[mid]) {
//                 // Keep search to left half
//                 right = mid - 1;
//             } else {
//                 // Target does not exist in left half, move to right
//                 left = mid + 1;
//             }
//         } else {
//             // Right half is perfectly sorted

//             // Check if target is in right half
//             if(nums[mid] < target && nums[right] >= target) {
//                 // Keep search to right half
//                 left = mid + 1;
//             } else {
//                 right = mid - 1;
//             }
//         }
//     }

//     return -1;
// }