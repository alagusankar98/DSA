int maxArea(const std::vector<int>& height) {
    const int n = static_cast<int>(height.size());
    int left = 0;
    int right = n - 1;
    int maxWater = 0;

    while(left < right) {
        const int currentLeft = height[left];
        const int currentRight = height[right];
        const int width = (right - left);
        maxWater = std::max(maxWater, (width * std::min(currentLeft, currentRight)));

        if(currentLeft < currentRight) {
            // Left is the bottleneck
            while((left < right) && (currentLeft >= height[left])) left++;
        } else {
            while((left < right) && (currentRight >= height[right])) right--;
        }
    }

    return maxWater;
}