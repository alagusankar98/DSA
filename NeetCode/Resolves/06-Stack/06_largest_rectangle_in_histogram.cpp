int largestRectangleArea(const std::vector<int>& heights) {
    const int n = static_cast<int>(heights.size());
    std::vector<int> heightStack;
    heightStack.reserve(heights.size());
    int maxArea = 0;

    for(int i = 0; i <= n; i++) {
        const int currentHeight = (i < n) ? heights[i] : 0;
        while(!heightStack.empty() && (currentHeight < heights[heightStack.back()])) {
            const int rightBoundary = i;
            const int poppedHeight = heights[heightStack.back()]; heightStack.pop_back();
            const int leftBoundary = !heightStack.empty() ? heightStack.back() : -1; // Comes AFTER popping
            const int width = (rightBoundary - leftBoundary) - 1;
            maxArea = std::max(maxArea, (width * poppedHeight));
        }
        if(i < n) heightStack.emplace_back(i);
    }

    return maxArea;
}