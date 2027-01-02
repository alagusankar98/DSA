struct QueenContext {
    std::vector<std::vector<std::string>>& resultVector;
    std::vector<std::string>& board;
    int n;
};

bool checkValidBoard(QueenContext& obj, int queenColIdx) {
    if(obj.board.empty()) return true;
    const int rows = static_cast<int>(obj.board.size());
    const int columns = obj.n;

    // Check Column
    for(int k = 0; k < rows; k++) {
        if (obj.board[k][queenColIdx] != '.') return false;
    }

    // (Up) Check diagonal to left
    // Approaches [0, 0]
    for(int rowIdx = (rows - 1), colIdx = (queenColIdx - 1); rowIdx >= 0 && colIdx >= 0; rowIdx--, colIdx--) {
        if (obj.board[rowIdx][colIdx] != '.') return false;
    }

    // (Up) Check diagonal to right
    // Approaches [0, columns - 1]
    for(int rowIdx = (rows - 1), colIdx = (queenColIdx + 1); rowIdx >= 0 && colIdx < columns; rowIdx--, colIdx++) {
        if (obj.board[rowIdx][colIdx] != '.') return false;
    }

    return true;
}

void queenHelper(QueenContext& obj, int i) {
    if(i >= obj.n) {
        obj.resultVector.push_back(obj.board);
        return;
    }

    for(int j = 0; j < obj.n; j++) {
        // Place Queen in (i, j)
        if(checkValidBoard(obj, j)) {
            obj.board.emplace_back(obj.n, '.');
            obj.board[i][j] = 'Q';
            // Recurse for next row
            queenHelper(obj, i + 1);
            obj.board.pop_back();
        }
    }
}

std::vector<std::vector<std::string>> solveNQueens(int n) {
    std::vector<std::vector<std::string>> resultVector;
    std::vector<std::string> board;
    board.reserve(n);

    QueenContext obj{resultVector, board, n};
    queenHelper(obj, 0);

    return resultVector;
}