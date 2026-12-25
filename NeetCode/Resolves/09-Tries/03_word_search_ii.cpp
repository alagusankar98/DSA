struct TrieNode {
    std::array<std::unique_ptr<TrieNode>, 26> next{};
    int wordIdx = -1;
};

struct SearchContext {
    public:
        const std::vector<std::vector<char>>& board;
        const std::vector<std::string>& words;
        std::vector<uint8_t>& seen;
        std::vector<std::string>& resultVector;
        int rows;
        int columns;
};

class Trie {
    private:
        std::unique_ptr<TrieNode> m_root;

        bool hasChildren(const TrieNode* node) const {
            if(!node) return false;
            for(auto& childNode : node->next) {
                if(childNode) {
                    return true;
                }
            }
            return false;
        }

        bool findWordsHelper(SearchContext& searchObj, TrieNode* node, int i, int j) {
            if(!node) return false;
            if(node->wordIdx != -1) {
                searchObj.resultVector.push_back(searchObj.words[node->wordIdx]);
                node->wordIdx = -1;
            }

            static constexpr std::array<std::pair<int, int>, 4> directionArray = {{{0, 1}, {0, -1}, {1,0}, {-1, 0}}};

            for(const auto& [rowOffset, colOffset] : directionArray) {
                if(int rowIdx = (i + rowOffset), colIdx = (j + colOffset); (rowIdx >= 0 && colIdx >= 0 && rowIdx < searchObj.rows && colIdx < searchObj.columns && !searchObj.seen[rowIdx * searchObj.columns + colIdx])) {
                    const int charIdx = static_cast<unsigned char>(searchObj.board[rowIdx][colIdx]) - 'a';
                    if(node->next[charIdx]) {
                        searchObj.seen[rowIdx * searchObj.columns + colIdx] = 1;
                        if (findWordsHelper(searchObj, node->next[charIdx].get(), rowIdx, colIdx)) {
                            // Pruning
                            node->next[charIdx].reset();
                        }
                        searchObj.seen[rowIdx * searchObj.columns + colIdx] = 0;
                    }
                }
            }

            return (node->wordIdx == -1) && !hasChildren(node);
        }
    public:
        Trie() {
            m_root = std::make_unique<TrieNode>();
        }

        Trie(Trie&& ) = default;
        Trie& operator=(Trie&& ) = default;

        void insertWord(std::string_view word, int idx) {
            TrieNode* current = m_root.get();
            for(const unsigned char c : word) {
                assert(std::islower(c));
                const int charIdx = c - 'a';
                if(!current->next[charIdx]) current->next[charIdx] = std::make_unique<TrieNode>();
                current = current->next[charIdx].get();
            }
            current->wordIdx = idx;
        }

        void accumulateWordsInBoard(const std::vector<std::vector<char>>& board, const std::vector<std::string>& words, std::vector<std::string>& resultVector) {
            const int rows = static_cast<int>(board.size());
            const int columns = static_cast<int>(board[0].size());
            std::vector<uint8_t> seen(rows*columns, 0);
            SearchContext searchObj(board, words, seen, resultVector, rows, columns);
            // Start search from every idx of board
            for(int i = 0; i < rows; i++) {
                for(int j = 0; j < columns; j++) {
                    const int charIdx = static_cast<unsigned char>(searchObj.board[i][j]) - 'a';
                    if(m_root->next[charIdx]) {
                        seen[i * columns + j] = 1;
                        if (findWordsHelper(searchObj, m_root->next[charIdx].get(), i, j)) {
                            // Pruning
                            m_root->next[charIdx].reset();
                        }
                        seen[i * columns + j] = 0;
                    }
                }
            }
        }

        ~Trie() {
            std::vector<std::unique_ptr<TrieNode>> trieStack;
            if(m_root) trieStack.push_back(std::move(m_root));

            while(!trieStack.empty()) {
                auto current = std::move(trieStack.back()); trieStack.pop_back();
                for(auto& node : current->next) {
                    if(node) trieStack.push_back(std::move(node));
                }
            }
        }
};

class Solution {
public:
    std::vector<std::string> findWords(const std::vector<std::vector<char>>& board, const std::vector<std::string>& words) {
        // Form a trie of words to be searched
        Trie trieObj;
        for(int i = 0; i < static_cast<int>(words.size()); i++) {
            trieObj.insertWord(words[i], i);
        }

        std::vector<std::string> resultVector;
        resultVector.reserve(words.size());

        trieObj.accumulateWordsInBoard(board, words, resultVector);

        return resultVector;
    }
};