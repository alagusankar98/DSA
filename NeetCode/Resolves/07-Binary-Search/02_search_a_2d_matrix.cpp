bool searchMatrix(const std::vector<std::vector<int>>& matrix, int target) {
    if(matrix.empty() || matrix[0].empty()) return false;
    const int rows = static_cast<int>(matrix.size());
    const int columns = static_cast<int>(matrix[0].size());

    int matchRowIdx = -1;
    int top = 0;
    int bottom = rows - 1;
    const int lastColumn = columns - 1;
    const int firstColumn = 0;

    while(top <= bottom) {
        const int mid = top + (bottom - top) / 2;

        if(matrix[mid][firstColumn] <= target && target <= matrix[mid][lastColumn]) {
            // Target present in this row
            matchRowIdx = mid;
            break;
        } else if (target < matrix[mid][firstColumn]) {
            // Target smaller than entire row
            // Go up
            bottom = mid - 1;
        } else {
            top = mid + 1;
        }
    }

    if(matchRowIdx == -1) return false;

    int left = 0;
    int right = columns - 1;
    while(left <= right) {
        const int mid = left + (right - left) / 2;

        if(matrix[matchRowIdx][mid] == target) {
            return true;
        } else if(matrix[matchRowIdx][mid] > target) {
            right = mid - 1;
        } else {
            left = mid + 1;
        }
    }

    return false;
}