int maxArea(const std::vector<int>& height) {
    const int n = static_cast<int>(height.size());
    int left = 0;
    int right = n - 1;
    int maxArea = 0;

    while(left < right) {
        const int width = (right - left);

        if(height[right] < height[left]) {
            maxArea = std::max(maxArea, (width * height[right]));
            right--;
        } else {
            maxArea = std::max(maxArea, (width * height[left]));
            left++;
        }
    }

    return maxArea;
}