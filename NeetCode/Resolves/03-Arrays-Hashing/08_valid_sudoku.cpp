bool isValidSudoku(const std::vector<std::vector<char>>& board) {
    std::array<uint16_t, 9> rowFlags{};
    std::array<uint16_t, 9> colFlags{};
    std::array<uint16_t, 9> boxFlags{};

    for(std::size_t i = 0; i < board.size(); i++) {
        for(std::size_t j = 0; j < board[i].size(); j++) {
            if(board[i][j] == '.') continue;

            const int charIdx = board[i][j] - '0';
            const int boxIdx = 3 * (i / 3) + (j / 3);
            const int mask = (1 << charIdx);

            if((rowFlags[i] | colFlags[j] | boxFlags[boxIdx]) & mask) return false;

            rowFlags[i] |= mask;
            colFlags[j] |= mask;
            boxFlags[boxIdx] |= mask;
        }
    }
    return true;
}