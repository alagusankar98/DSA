bool searchMatrix(const std::vector<std::vector<int>>& matrix, int target) {
    if(matrix.empty() || matrix[0].empty()) return false;
    const int rows = static_cast<int>(matrix.size());
    const int columns = static_cast<int>(matrix[0].size());

    int matchRow = -1;
    int left = 0;
    int right = rows - 1;
    while(left <= right) {
        const int mid = left + (right - left) / 2;

        if(matrix[mid][0] <= target && matrix[mid][columns - 1] >= target) {
            matchRow = mid;
            break;
        } else if(matrix[mid][0] > target) {
            right = mid - 1;
        } else {
            left = mid + 1;
        }
    }

    if(matchRow == -1) return false; // No row match
    left = 0;
    right = columns - 1;
    while(left <= right) {
        const int mid = left + (right - left) / 2;

        if(matrix[matchRow][mid] == target) {
            return true;
        } else if(matrix[matchRow][mid] < target) {
            left = mid + 1;
        } else {
            right = mid - 1;
        }
    }

    return false;
}