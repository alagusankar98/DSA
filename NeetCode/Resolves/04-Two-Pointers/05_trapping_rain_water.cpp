int trap(const std::vector<int>& height) {
    const int n = static_cast<int>(height.size());
    int left = 0;
    int right = n - 1;
    int leftMax = std::numeric_limits<int>::min();
    int rightMax = leftMax;
    int totalArea = 0;

    while(left < right) {
        leftMax = std::max(leftMax, height[left]);
        rightMax = std::max(rightMax, height[right]);

        if(leftMax < rightMax) {
            totalArea += (leftMax - height[left]);
            left++;
        } else {
            totalArea += (rightMax - height[right]);
            right--;
        }
    }
    return totalArea;
}