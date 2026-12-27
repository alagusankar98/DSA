struct SearchContext {
    const std::vector<std::vector<char>>& board;
    std::vector<uint8_t>& seen;
    const int rows;
    const int columns;
};

bool searchWord(SearchContext& searchObj, int i, int j, const char* begin, const char* end) {
    if(begin >= end) return true;

    static constexpr std::array<std::pair<int, int>, 4> directionArray = {{{1, 0}, {-1, 0}, {0, 1}, {0, -1}}};
    for(const auto& [rowOffset, colOffset] : directionArray) {
        if(int rowIdx = (i + rowOffset), colIdx = (j + colOffset); (rowIdx >= 0 && colIdx >= 0 && rowIdx < searchObj.rows && colIdx < searchObj.columns && !searchObj.seen[rowIdx * searchObj.columns + colIdx])) {
            if(searchObj.board[rowIdx][colIdx] == *begin) {
                searchObj.seen[rowIdx * searchObj.columns + colIdx] = 1;
                if(searchWord(searchObj, rowIdx, colIdx, begin + 1, end)) return true;
                searchObj.seen[rowIdx * searchObj.columns + colIdx] = 0;
            }
        }
    }
    return false;
}

bool exist(const std::vector<std::vector<char>>& board, std::string_view word) {
    const int rows = static_cast<int>(board.size());
    const int columns = static_cast<int>(board[0].size());
    std::vector<uint8_t> seen(rows * columns, 0);
    SearchContext searchObj{board, seen, rows, columns};
    const char* begin = word.data();
    const char* end = begin + word.size();

    for(int i = 0; i < searchObj.rows; i++) {
        for(int j = 0; j < searchObj.columns; j++) {
            if(searchObj.board[i][j] == *begin) {
                searchObj.seen[i * searchObj.columns + j] = 1;
                if(searchWord(searchObj, i, j, begin + 1, end)) return true;
                searchObj.seen[i * searchObj.columns + j] = 0;
            }
        }
    }
    return false;
}