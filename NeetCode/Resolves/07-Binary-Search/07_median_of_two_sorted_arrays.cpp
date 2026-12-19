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
        const int leftMaxToSectionA = (sectionA > 0) ? nums1[sectionA - 1] : std::numeric_limits<int>::min();
        const int rightMinToSectionA = (sectionA < n1) ? nums1[sectionA] : std::numeric_limits<int>::max();
        const int leftMaxToSectionB = (sectionB > 0) ? nums2[sectionB - 1] : std::numeric_limits<int>::min();
        const int rightMinToSectionB = (sectionB < n2) ? nums2[sectionB] : std::numeric_limits<int>::max();

        if(leftMaxToSectionA <= rightMinToSectionB && leftMaxToSectionB <= rightMinToSectionA) {
            // Combined left half is sorted
            if((n1 + n2) & 1) {
                // Odd case
                return static_cast<double>(std::max(leftMaxToSectionA, leftMaxToSectionB));
            } else {
                return (static_cast<double>(std::max(leftMaxToSectionA, leftMaxToSectionB)) + std::min(rightMinToSectionB, rightMinToSectionA)) / 2;
            }
        } else if (leftMaxToSectionA > rightMinToSectionB) {
            // Left half has more elements. Give up
            rightA = sectionA - 1;
        } else {
            leftA = sectionA + 1;
        }
    }
    return -1;
}