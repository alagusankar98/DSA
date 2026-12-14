bool isValidSudoku(const std::vector<std::vector<char>>& board) {
    std::array<uint16_t, 9> boxFlags{};
    std::array<uint16_t, 9> rowFlags{};
    std::array<uint16_t, 9> colFlags{};

    for(std::size_t i = 0; i < board.size(); i++) {
        for(std::size_t j = 0; j < board[i].size(); j++) {
            if(board[i][j] == '.') continue;
            const int digit = static_cast<char>(board[i][j]) - '0';
            const uint16_t mask = (1u << digit);
            const int boxIdx = 3 * (i / 3) + (j / 3);

            if((rowFlags[i] | colFlags[j] | boxFlags[boxIdx]) & mask) {
                return false;
            }

            rowFlags[i] |= mask;
            colFlags[j] |= mask;
            boxFlags[boxIdx] |= mask;
        }
    }
    return true;
}