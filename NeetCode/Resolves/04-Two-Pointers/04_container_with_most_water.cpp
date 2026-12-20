int maxArea(const std::vector<int>& height) {
    int maxWater = 0;
    const int n = static_cast<int>(height.size());
    int left = 0;
    int right = n - 1;

    while(left < right) {
        const int width = (right - left);
        const int currentLeft = height[left];
        const int currentRight = height[right];
        maxWater = std::max(maxWater, (width * std::min(currentLeft, currentRight)));

        if(currentLeft < currentRight) {
            while((left + 1 < right) && (currentLeft >= height[left + 1])) left++;
            left++;
        } else {
            while((left + 1 < right) && (currentRight >= height[right - 1])) right--;
            right--;
        }
    }
    return maxWater;
}