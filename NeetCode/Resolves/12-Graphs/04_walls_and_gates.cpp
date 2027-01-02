void wallsAndGates(std::vector<std::vector<int>>& rooms) {
    const int rows = static_cast<int>(rooms.size());
    const int columns = static_cast<int>(rooms[0].size());
    
    std::vector<std::pair<int, int>> bfsVector;
    bfsVector.reserve(rows * columns);
    for(int i = 0; i < rows; i++) {
        for(int j = 0; j < columns; j++) {
            if(rooms[i][j] == 0) bfsVector.emplace_back(i, j);
        }
    }

    std::size_t read = 0;
    static constexpr std::array<std::pair<int, int>, 4> directionArray = {{{-1, 0}, {1, 0}, {0, -1}, {0, 1}}};
    while(read < bfsVector.size()) {
        auto [r, c] = bfsVector[read]; read++;
        const int existingVal = rooms[r][c];
        
        for(const auto& [rowOffset, colOffset] : directionArray) {
            if(const int rowIdx = (r + rowOffset), colIdx = (c + colOffset); (rowIdx >= 0 && colIdx >= 0 && rowIdx < rows && colIdx < columns && (rooms[rowIdx][colIdx] > (existingVal + 1)))) {
                rooms[rowIdx][colIdx] = existingVal + 1;
                bfsVector.emplace_back(rowIdx, colIdx);
            }
        }
    }
}