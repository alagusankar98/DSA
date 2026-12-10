int trap(const std::vector<int>& height) {
    const int n = static_cast<int>(height.size());
    int maxHeightLeft = 0;
    int maxHeightRight = 0;
    int left = 0;
    int right = n - 1;
    int totalWater = 0;

    while(left < right) {
        maxHeightLeft = std::max(height[left], maxHeightLeft);
        maxHeightRight = std::max(height[right], maxHeightRight);

        if(maxHeightLeft < maxHeightRight) {
            totalWater += (maxHeightLeft - height[left]);
            left++;
        } else {
            totalWater += (maxHeightRight - height[right]);
            right--;
        }
    }
    return totalWater;
}