class Solution {
public:
    struct SearchContext {
        const std::vector<std::vector<char>>& board;
        const std::vector<std::string>& words;
        std::vector<std::string>& resultVector;
        std::vector<uint8_t>& seen;
        int rows;
        int columns;
    };
    struct TrieNode {
        std::array<std::unique_ptr<TrieNode>, 26> next{};
        int wordIdx = -1;
    };

    class Trie {
        private:
            std::unique_ptr<TrieNode> m_root;

            bool hasChildren(const TrieNode& node) const {
                for(const auto& current : node.next) {
                    if(current) return true;
                }
                return false;
            }

            bool searchHelper(TrieNode& node, SearchContext& searchObj, int i, int j) {
                if(node.wordIdx >= 0) {
                    searchObj.resultVector.push_back(searchObj.words[node.wordIdx]);
                    node.wordIdx = -1;
                }

                static constexpr std::array<std::pair<int, int>, 4> directionArray = {{{0, 1}, {0, -1}, {1, 0}, {-1, 0}}};

                for(const auto& [rowOffset, colOffset] : directionArray) {
                    if(int rowIdx = (i + rowOffset), colIdx = (j + colOffset); (rowIdx >= 0 && colIdx >= 0 && rowIdx < searchObj.rows && colIdx < searchObj.columns && !searchObj.seen[rowIdx * searchObj.columns + colIdx])) {
                        const int charIdx = static_cast<unsigned char>(searchObj.board[rowIdx][colIdx]) - 'a';
                        if(node.next[charIdx]) {
                            searchObj.seen[rowIdx * searchObj.columns + colIdx] = 1;
                            if(searchHelper(*node.next[charIdx], searchObj, rowIdx, colIdx)) {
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

            void accumulateWords(const std::vector<std::vector<char>>& board, const std::vector<std::string>& words, std::vector<std::string>& resultVector) {
                int rows = static_cast<int>(board.size());
                int columns = static_cast<int>(board[0].size());
                std::vector<uint8_t> seen(rows * columns, 0);

                SearchContext searchObj{board, words, resultVector, seen, rows, columns};
                for(int i = 0; i < searchObj.rows; i++) {
                    for(int j = 0; j < searchObj.columns; j++) {
                        const int charIdx = static_cast<unsigned char>(searchObj.board[i][j]) - 'a';
                        if(m_root->next[charIdx]) {
                            searchObj.seen[i * searchObj.columns + j] = 1;
                            if(searchHelper(*m_root->next[charIdx], searchObj, i, j)) {
                                m_root->next[charIdx].reset();
                            }
                            searchObj.seen[i * searchObj.columns + j] = 0;
                        }
                    }
                }
            }
    };
    std::vector<std::string> findWords(const std::vector<std::vector<char>>& board, const std::vector<std::string>& words) {
        Trie trieObj;
        const int n = static_cast<int>(words.size());
        for(int i = 0; i < n; i++) {
            trieObj.addWord(words[i], i);
        }

        std::vector<std::string> resultVector;
        resultVector.reserve(n);

        trieObj.accumulateWords(board, words, resultVector);
        return resultVector;
    }
};