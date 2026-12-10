int maxArea(const std::vector<int>& height) {
    const int n = static_cast<int>(height.size());
    int left = 0;
    int right = n - 1;
    int totalArea = 0;

    while(left < right) {
        const int currentRight = height[right];
        const int currentLeft = height[left];
        const int width = (right - left);
        totalArea = std::max(totalArea, width * std::min(currentRight, currentLeft));

        if(currentRight > currentLeft) {
            while(left < right && (currentLeft >= height[left])) left++;
        } else {
            while(left < right && (currentRight >= height[right])) right--;
        }
    }
    return totalArea;
}