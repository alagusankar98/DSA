bool searchMatrix(const std::vector<std::vector<int>>& matrix, int target) {
    if(matrix.empty()) return false;
    const int rows = static_cast<int>(matrix.size());
    const int columns = static_cast<int>(matrix[0].size());

    // Find row idx first
    int targetRowIdx = 0;
    int left = 0;
    int right = rows - 1;

    while(left <= right) {
        targetRowIdx = left + (right - left) / 2;

        if(matrix[targetRowIdx][0] == target) {
            return true;
        } else if(matrix[targetRowIdx][0] < target) {
            left = targetRowIdx + 1;
        } else {
            right = targetRowIdx - 1;
        }
    }

    targetRowIdx = right;
    if(targetRowIdx < 0) return false;
    left = 0;
    right = columns - 1;

    while(left <= right) {
        const int targetColIdx = left + (right - left) / 2;

        if(matrix[targetRowIdx][targetColIdx] == target) {
            return true;
        } else if(matrix[targetRowIdx][targetColIdx] < target) {
            left = targetColIdx + 1;
        } else {
            right = targetColIdx - 1;
        }
    }

    return false;
}