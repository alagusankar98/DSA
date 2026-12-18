bool searchMatrix(const std::vector<vector<int>>& matrix, int target) {
    if(matrix.empty() || matrix[0].empty()) return false;
    const int rows = static_cast<int>(matrix.size());
    const int columns = static_cast<int>(matrix[0].size());

    int matchRowIdx = -1;
    int top = 0;
    int bottom = rows - 1;
    const int firstColumnIdx = 0;
    const int lastColumnIdx = columns - 1;
    while(top <= bottom) {
        const int matchRow = top + (bottom - top) / 2;

        if(matrix[matchRow][firstColumnIdx] <= target && matrix[matchRow][lastColumnIdx] >= target) {
            // Target exists in this row
            matchRowIdx = matchRow;
            break;
        } else if (matrix[matchRow][firstColumnIdx] > target) {
            // First element greater than target
            // target lies somewhere at top
            bottom = matchRow - 1;
        } else {
            top = matchRow + 1;
        }
    }

    if(matchRowIdx == -1) return false; // No matching row found

    int left = 0;
    int right = columns - 1;
    while(left <= right) {
        const int matchColIdx = left + (right - left) / 2;

        if(matrix[matchRowIdx][matchColIdx] == target) {
            return true;
        } else if (matrix[matchRowIdx][matchColIdx] > target) {
            // Move search space to left
            right = matchColIdx - 1;
        } else {
            left = matchColIdx + 1;
        }
    }

    return false;
}