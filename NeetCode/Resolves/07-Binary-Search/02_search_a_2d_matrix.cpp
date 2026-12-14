bool searchMatrix(const std::vector<std::vector<int>>& matrix, int target) {
    if(matrix.empty() || matrix[0].empty()) return false;
    const int rows = static_cast<int>(matrix.size());
    const int columns = static_cast<int>(matrix[0].size());

    int matchRow = -1;
    int left = 0;
    int right = rows - 1;

    while(left <= right) {
        const int matchRowIdx = left + (right - left) / 2;

        if(matrix[matchRowIdx][0] <= target && target <= matrix[matchRowIdx][columns - 1]) {
            matchRow = matchRowIdx;
            break;
        } else if(matrix[matchRowIdx][0] < target) {
            // Move down
            left = matchRowIdx + 1;
        } else {
            // Move down
            right = matchRowIdx - 1;
        }
    }

    if(matchRow == -1) return false;

    left = 0;
    right = columns - 1;
    while(left <= right) {
        const int matchColIdx = left + (right - left) / 2;

        if(matrix[matchRow][matchColIdx] == target) {
            return true;
        } else if(matrix[matchRow][matchColIdx] < target) {
            left = matchColIdx + 1;
        } else {
            right = matchColIdx - 1;
        }
    }
    return false;
}