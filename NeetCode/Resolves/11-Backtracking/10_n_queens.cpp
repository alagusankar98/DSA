bool checkValidBoard(const std::vector<std::string>& board) {
    const int n = static_cast<int>(board.size());
    for(int i = 0; i < n; i++) {
        for(int j = 0; j < n; j++) {
            if(board[i][j] == '.') continue;

            // Check row (left and right)
            for(int k = 0; k < n; k++) {
                if(j != k && board[i][k] != '.') return false;
            }

            // Check column (up and down)
            for(int k = 0; k < n; k++) {
                if(i != k && board[k][j] != '.') return false;
            }

            // Check diagonal
            // Bottom left, Bottom right, Top left, Top right
            static constexpr std::array<std::pair<int, int>, 4> diagonalArray = {{{1, 1}, {-1, 1}, {1, -1}, {-1, -1}}};

            for(const auto& [rowOffset, colOffset] : diagonalArray) {
                int rowIdx = i;
                int colIdx = j;
                while(rowIdx >= 0 && rowIdx < n && colIdx >= 0 && colIdx < n) {
                    if(i != rowIdx && j != colIdx && board[rowIdx][colIdx] != '.') return false;
                    rowIdx += rowOffset;
                    colIdx += colOffset;
                }
            }
        }
    }

    return true;
}

struct QueenContext {
    std::vector<std::vector<std::string>>& resultVector;
    std::vector<std::string>& board;
};

void queenHelper(QueenContext& obj, std::size_t i) {
    if(i >= obj.board.size()) {
        obj.resultVector.push_back(obj.board);
        return;
    }

    for(std::size_t j = 0; j < obj.board.size(); j++) {
        // Place Queen in (i, j)
        obj.board[i][j] = 'Q';
        if(checkValidBoard(obj.board)) {
            // Recurse for next row
            queenHelper(obj, i + 1);
        }
        obj.board[i][j] = '.';
    }
}

std::vector<std::vector<std::string>> solveNQueens(int n) {
    std::vector<std::vector<std::string>> resultVector;
    std::vector<std::string> board(n, std::string(n, '.'));

    QueenContext obj{resultVector, board};
    queenHelper(obj, 0);

    return resultVector;
}