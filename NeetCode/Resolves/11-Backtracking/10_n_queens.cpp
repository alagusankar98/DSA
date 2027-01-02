struct QueenContext {
    std::vector<std::vector<std::string>>& resultVector;
    std::vector<std::string>& board;
    int n;
    std::vector<uint8_t>& columnsUsed;
    std::vector<uint8_t>& leftDiagonalsUsed;
    std::vector<uint8_t>& rightDiagonalsUsed;
};

void queenHelper(QueenContext& obj, int i) {
    if(i >= obj.n) {
        obj.resultVector.push_back(obj.board);
        return;
    }

    for(int j = 0; j < obj.n; j++) {
        const int leftDiagonalIdx = (i - j) + (obj.n - 1);
        const int rightDiagonalIdx = (i + j);

        // Set/Reset column and diagonals
        auto SetPositionValues = [&](const int val) {
            obj.columnsUsed[j] = val;
            obj.leftDiagonalsUsed[leftDiagonalIdx] = val;
            obj.rightDiagonalsUsed[rightDiagonalIdx] = val;
        };

        // Place Queen in (i, j) after checking column and diagonals
        if(!(obj.columnsUsed[j] || obj.leftDiagonalsUsed[leftDiagonalIdx] || obj.rightDiagonalsUsed[rightDiagonalIdx])) {
            obj.board[i][j] = 'Q';
            SetPositionValues(1);

            // Recurse for next row
            queenHelper(obj, i + 1);

            SetPositionValues(0);
            obj.board[i][j] = '.';
        }
    }
}

std::vector<std::vector<std::string>> solveNQueens(int n) {
    std::vector<std::vector<std::string>> resultVector;
    std::vector<std::string> board(n, std::string(n, '.'));
    std::vector<uint8_t> columnsUsed(n, 0);
    std::vector<uint8_t> leftDiagonalsUsed(2*n - 1, 0);
    std::vector<uint8_t> rightDiagonalsUsed(2*n - 1, 0);

    QueenContext obj{resultVector, board, n, columnsUsed, leftDiagonalsUsed, rightDiagonalsUsed};
    queenHelper(obj, 0);

    return resultVector;
}