int largestRectangleArea(const std::vector<int>& heights) {
    const int n = static_cast<int>(heights.size());
    std::vector<int> heightStack;
    heightStack.reserve(n);
    int maxArea = 0;

    for(int i = 0; i <= n; i++) {
        const int currentHeight = (i < n) ? heights[i] : 0;
        const int lastInside = (i - 1);
        while(!heightStack.empty() && currentHeight < heights[heightStack.back()]) {
            const int poppedHeight = heights[heightStack.back()]; heightStack.pop_back();
            const int leftBoundary = !heightStack.empty() ? heightStack.back() : -1;
            const int width = lastInside - leftBoundary;
            maxArea = std::max(maxArea, (width * poppedHeight));
        }
        heightStack.push_back(i);
    }
    return maxArea;
}