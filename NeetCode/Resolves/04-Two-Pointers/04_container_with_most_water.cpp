int maxArea(const std::vector<int>& height) {
    const int n = static_cast<int>(height.size());
    int left = 0;
    int right = n - 1;
    int maxWater = 0;

    while(left < right) {
        const int width = (right - left);
        maxWater = std::max(maxWater, (width * std::min(height[left], height[right])));

        if(height[left] < height[right]) {
            // Left is the bottleneck
            // Move left to first height above it
            const int currentLeft = height[left];
            while((left < right) && (currentLeft >= height[left])) left++;
        } else {
            const int currentRight = height[right];
            while((left < right) && (currentRight >= height[right])) right--;
        }
    }

    return maxWater;
}