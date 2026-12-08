int maxArea(const std::vector<int>& height) {
    const int n = static_cast<int>(height.size());
    int left = 0;
    int right = n - 1;
    int maxWater = 0;

    while(left < right) {
        if(height[left] < height[right]) {
            // Left is the bottleneck
            maxWater = std::max(maxWater, ((right - left) * height[left]));
            left++;
        } else {
            maxWater = std::max(maxWater, ((right - left) * height[right]));
            right--;
        }
    }
    return maxWater;
}