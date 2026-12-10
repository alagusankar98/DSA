int trap(const std::vector<int>& height) {
    const int n = static_cast<int>(height.size());
    int left = 0;
    int right = n - 1;
    int maxLeft = 0;
    int maxRight = 0;
    int totalWater = 0;

    while(left < right) {
        if(height[left] < height[right]) {
            maxLeft = std::max(maxLeft, height[left]);
            totalWater += (maxLeft - height[left]);
            left++;
        } else {
            maxRight = std::max(maxRight, height[right]);
            totalWater += (maxRight - height[right]);
            right--;
        }
    }
    return totalWater;
}