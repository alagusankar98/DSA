struct TrieNode {
    std::array<std::unique_ptr<TrieNode>, 26> next{};
    int wordIdx = -1;
};

struct SearchContext {
    const std::vector<std::vector<char>>& board;
    const std::vector<std::string>& words;
    std::vector<std::string>& resultVector;
    std::vector<uint8_t>& seen;
    const int rows;
    const int columns;
};

class Trie {
    private:
        std::unique_ptr<TrieNode> m_root;

        bool hasChildren(const TrieNode& node) const {
            for(auto& current : node.next) {
                if(current) return true;
            }
            return false;
        }

        bool searchHelper(SearchContext& searchObj, TrieNode& node, int i, int j) {
            if(node.wordIdx >= 0) {
                searchObj.resultVector.push_back(searchObj.words[node.wordIdx]);
                node.wordIdx = -1; // Reset to avoid duplicates
            }

            static constexpr std::array<std::pair<int, int>, 4> directionArray = {{{1, 0}, {-1, 0}, {0, 1}, {0, -1}}};

            for(const auto& [rowOffset, colOffset] : directionArray) {
                if(int rowIdx = (i + rowOffset), colIdx = (j + colOffset); (rowIdx >= 0 && rowIdx < searchObj.rows && colIdx >= 0 && colIdx < searchObj.columns && !searchObj.seen[rowIdx * searchObj.columns + colIdx])) {
                    const int charIdx = static_cast<unsigned char>(searchObj.board[rowIdx][colIdx]) - 'a';
                    if(node.next[charIdx]) {
                        searchObj.seen[rowIdx * searchObj.columns + colIdx] = 1;
                        if(searchHelper(searchObj, *node.next[charIdx], rowIdx, colIdx)) {
                            // Cull node
                            node.next[charIdx].reset();
                        }
                        searchObj.seen[rowIdx * searchObj.columns + colIdx] = 0;
                    }
                }
            }

            return (node.wordIdx == -1) && !hasChildren(node);
        }

    public:
        Trie() {
            m_root = std::make_unique<TrieNode>();
        }

        void addWord(std::string_view word, int wordIdx) {
            TrieNode* current = m_root.get();
            for(const unsigned char c : word) {
                assert(std::islower(c));
                const int charIdx = c - 'a';
                if(!current->next[charIdx]) current->next[charIdx] = std::make_unique<TrieNode>();
                current = current->next[charIdx].get();
            }
            current->wordIdx = wordIdx;
        }

        std::vector<std::string> accumulateWords(const std::vector<std::vector<char>>& board, const std::vector<std::string>& words) {
            const int rows = static_cast<int>(board.size());
            const int columns = static_cast<int>(board[0].size());
            std::vector<uint8_t> seen(rows * columns, 0);
            std::vector<std::string> resultVector;
            resultVector.reserve(words.size());

            SearchContext searchObj{board, words, resultVector, seen, rows, columns};
            TrieNode* firstCharNode = m_root.get();

            for(int i = 0; i < searchObj.rows; i++) {
                for(int j = 0; j < searchObj.columns; j++) {
                    const int charIdx = static_cast<unsigned char>(searchObj.board[i][j]) - 'a';
                    if(firstCharNode->next[charIdx]) {
                        seen[i * searchObj.columns + j] = 1;
                        if(searchHelper(searchObj, *firstCharNode->next[charIdx], i, j)) {
                            // Cull node
                            firstCharNode->next[charIdx].reset();
                        }
                        seen[i * searchObj.columns + j] = 0;
                    }
                }
            }

            return resultVector;
        }
};

class Solution {
public:
    std::vector<std::string> findWords(const std::vector<std::vector<char>>& board, const std::vector<std::string>& words) {
        Trie trieObj;

        for(int i = 0; i < static_cast<int>(words.size()); i++) {
            trieObj.addWord(words[i], i);
        }

        return trieObj.accumulateWords(board, words);
    }
};