double findMedianSortedArrays(const std::vector<int>& nums1, const std::vector<int>& nums2) {
    const int n1 = static_cast<int>(nums1.size());
    const int n2 = static_cast<int>(nums2.size());
    if(n1 > n2) return findMedianSortedArrays(nums2, nums1);
    const int combinedHalf = (n1 + n2 + 1) / 2;
    int leftA = 0;
    int rightA = n1;

    while(leftA <= rightA) {
        const int sectionA = leftA + (rightA - leftA) / 2;
        const int sectionB = combinedHalf - sectionA;

        const int maxLeftToSectionA = (sectionA > 0) ? nums1[sectionA - 1] : std::numeric_limits<int>::min();
        const int minRightToSectionA = (sectionA < n1) ? nums1[sectionA] : std::numeric_limits<int>::max();
        const int maxLeftToSectionB = (sectionB > 0) ? nums2[sectionB - 1] : std::numeric_limits<int>::min();
        const int minRightToSectionB = (sectionB < n2) ? nums2[sectionB] : std::numeric_limits<int>::max();

        if(maxLeftToSectionA <= minRightToSectionB && maxLeftToSectionB <= minRightToSectionA) {
            // Left half of both arrays smaller than right half of both arrays
            // Valid cuts

            // If (n1 + n2) is odd
            if((n1 + n2) & 1) {
                // Left has one more element because of how combinedHalf was setup
                return static_cast<double>(std::max(maxLeftToSectionA, maxLeftToSectionB)); // We need last element in combined left half
            } else {
                // Even count
                // Last element from left half and first element from right half
                return static_cast<double>(std::max(maxLeftToSectionA, maxLeftToSectionB) + std::min(minRightToSectionA, minRightToSectionB)) / 2;
            }
        } else if(maxLeftToSectionA >= minRightToSectionB) {
            // Left has one more element in combined half
            rightA = sectionA - 1;
        } else {
            leftA = sectionA + 1;
        }
    }
    return -1;
}