bool searchMatrix(const std::vector<std::vector<int>>& matrix, int target) {
    if(matrix.empty() || matrix[0].empty()) return false;
    const int rows = static_cast<int>(matrix.size());
    const int columns = static_cast<int>(matrix[0].size());
    int matchRowIdx = -1;
    int top = 0;
    int bottom = rows - 1;
    const int lastColumn = columns - 1;

    while(top <= bottom) {
        const int midRow = top + (bottom - top) / 2;

        if(matrix[midRow][0] <= target && target <= matrix[midRow][lastColumn]) {
            matchRowIdx = midRow;
            break;
        } else if(matrix[midRow][0] > target) {
            // Move up
            bottom = midRow - 1;
        } else {
            top = midRow + 1;
        }
    }

    if(matchRowIdx == -1) return false;

    int left = 0;
    int right = columns - 1;
    while(left <= right) {
        const int matchColIdx = left + (right - left) / 2;

        if(matrix[matchRowIdx][matchColIdx] == target) {
            return true;
        } else if (matrix[matchRowIdx][matchColIdx] > target) {
            right = matchColIdx - 1;
        } else {
            left = matchColIdx + 1;
        }
    }

    return false;
}