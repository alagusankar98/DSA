bool isValidSudoku(const std::vector<std::vector<char>>& board) {
    std::array<uint16_t, 9> boxFlags{};
    std::array<uint16_t, 9> rowFlags{};
    std::array<uint16_t, 9> columnFlags{};

    for(size_t i = 0; i < board.size(); i++) {
        for(size_t j = 0; j < board[i].size(); j++) {
            if(board[i][j] == '.') continue;

            size_t charIdx = board[i][j] - '0';
            size_t boxIdx = 3 * (i / 3) + (j / 3);
            uint16_t mask = 1 << charIdx;

            if((rowFlags[i] | columnFlags[j] | boxFlags[boxIdx]) & mask) return false;

            rowFlags[i] |= mask;
            columnFlags[j] |= mask;
            boxFlags[boxIdx] |= mask;
        }
    }
    return true;
}