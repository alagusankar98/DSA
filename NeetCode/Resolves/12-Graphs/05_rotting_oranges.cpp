int orangesRotting(const std::vector<vector<int>>& grid) {
    const int rows = static_cast<int>(grid.size());
    const int columns = static_cast<int>(grid[0].size());
    static constexpr std::array<std::pair<int, int>, 4> directionArray = {{{-1, 0}, {1, 0}, {0, -1}, {0, 1}}};

    std::vector<std::pair<int, int>> bfsVector;
    bfsVector.reserve(rows * columns);
    std::vector<int> gridCopy;
    gridCopy.reserve(rows * columns);

    // Collect rotten oranges in queue
    int freshOranges = 0;
    for(int i = 0; i < rows; i++) {
        for(int j = 0; j < columns; j++) {
            gridCopy.push_back(grid[i][j]);
            if(grid[i][j] == 2) {
                bfsVector.emplace_back(i, j);
            } else if (grid[i][j] == 1) {
                freshOranges++;
            }
        }
    }

    std::size_t read = 0;
    int timeToFullyRot = 0;
    while(freshOranges > 0 && read < bfsVector.size()) {
        std::size_t rottenOranges = bfsVector.size();
        timeToFullyRot++;
        // Process all rottenOranges
        while(read < rottenOranges) {
            auto [r, c] = bfsVector[read]; read++;

            for(const auto& [rowOffset, colOffset] : directionArray) {
                if(const int rowIdx = (r + rowOffset), colIdx = (c + colOffset); (rowIdx >= 0 && rowIdx < rows && colIdx >= 0 && colIdx < columns && gridCopy[rowIdx * columns + colIdx] == 1)) {
                    gridCopy[rowIdx * columns + colIdx] = 2;
                    bfsVector.emplace_back(rowIdx, colIdx);
                    if(--freshOranges == 0) return timeToFullyRot;
                }
            }
        }
    }
    return (freshOranges == 0) ? timeToFullyRot : -1;
}