int numIslands(const std::vector<std::vector<char>>& grid) {
    const int rows = static_cast<int>(grid.size());
    const int columns = static_cast<int>(grid[0].size());
    static constexpr std::array<std::pair<int, int>, 4> directionArray = {{{0, 1}, {0, -1}, {1, 0}, {-1, 0}}};

    std::vector<uint8_t> seen(rows*columns, 0);
    std::vector<std::pair<int, int>> bfsVector;
    bfsVector.reserve(rows*columns);
    int numberOfIslands = 0;

    for(int i = 0; i < rows; i++) {
        for(int j = 0; j < columns; j++) {
            if(grid[i][j] != '1' || seen[i*columns + j]) continue;

            seen[i * columns + j] = 1;
            bfsVector.emplace_back(i, j);
            std::size_t read = 0;

            while(read < bfsVector.size()) {
                auto [r, c] = bfsVector[read]; read++;

                for(const auto& [rowOffset, colOffset] : directionArray) {
                    if(const int rowIdx = (r + rowOffset), colIdx = (c + colOffset); (rowIdx >= 0 && colIdx >= 0 && rowIdx < rows && colIdx < columns && grid[rowIdx][colIdx] == '1' && !seen[rowIdx * columns + colIdx])) {
                        seen[rowIdx * columns + colIdx] = 1;
                        bfsVector.emplace_back(rowIdx, colIdx);
                    }
                }
            }
            numberOfIslands++;
            bfsVector.clear();
        }
    }
    return numberOfIslands;
}