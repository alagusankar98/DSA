bool isValidSudoku(const std::vector<std::vector<char>>& board) {
    std::array<uint16_t, 9> rowFlags{};
    std::array<uint16_t, 9> columnFlags{};
    std::array<uint16_t, 9> boxFlags{};
    for(size_t i = 0; i < board.size(); i++) {
        for(size_t j = 0; j < board[i].size(); j++) {
            if(board[i][j] == '.') continue;
            size_t charIdx = static_cast<size_t>(board[i][j] - '0');

            if((rowFlags[i] >> charIdx) & 1) return false;
            if((columnFlags[j] >> charIdx) & 1) return false;

            int boxIdx = 3 * (i / 3) + (j / 3);
            if((boxFlags[boxIdx] >> charIdx) & 1) return false;

            rowFlags[i] |= (1 << charIdx);
            columnFlags[j] |= (1 << charIdx);
            boxFlags[boxIdx] |= (1 << charIdx);
        }
    }
    return true;
}