struct TrieNode {
    std::array<std::unique_ptr<TrieNode>, 26> next{};
    bool isEndOfWord = false;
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

        bool findWordsHelper(TrieNode* node, const std::vector<std::vector<char>>& board, int i, int j, std::vector<uint8_t>& seen, std::vector<std::string>& resultVector, std::string& wordSoFar) {
            if(!node) return false;
            if(node->isEndOfWord) {
                resultVector.push_back(wordSoFar);
                node->isEndOfWord = false;
            }

            const int rows = static_cast<int>(board.size());
            const int columns = static_cast<int>(board[0].size());
            static constexpr std::array<std::pair<int, int>, 4> directionArray = {{{0, 1}, {0, -1}, {1,0}, {-1, 0}}};

            for(const auto& [rowOffset, colOffset] : directionArray) {
                if(int rowIdx = (i + rowOffset), colIdx = (j + colOffset); (rowIdx >= 0 && colIdx >= 0 && rowIdx < rows && colIdx < columns && !seen[rowIdx * columns + colIdx])) {
                    const int charIdx = static_cast<unsigned char>(board[rowIdx][colIdx]) - 'a';
                    if(node->next[charIdx]) {
                        seen[rowIdx * columns + colIdx] = 1;
                        wordSoFar.push_back(board[rowIdx][colIdx]);
                        if (findWordsHelper(node->next[charIdx].get(), board, rowIdx, colIdx, seen, resultVector, wordSoFar)) {
                            // Pruning
                            node->next[charIdx].reset();
                        }
                        wordSoFar.pop_back();
                        seen[rowIdx * columns + colIdx] = 0;
                    }
                }
            }

            return !node->isEndOfWord && !hasChildren(node);
        }
    public:
        Trie() {
            m_root = std::make_unique<TrieNode>();
        }

        Trie(Trie&& ) = default;
        Trie& operator=(Trie&& ) = default;

        void insertWord(std::string_view word) {
            TrieNode* current = m_root.get();
            for(const unsigned char c : word) {
                assert(std::islower(c));
                const int charIdx = c - 'a';
                if(!current->next[charIdx]) current->next[charIdx] = std::make_unique<TrieNode>();
                current = current->next[charIdx].get();
            }
            current->isEndOfWord = true;
        }

        void accumulateWordsInBoard(const std::vector<std::vector<char>>& board, std::vector<std::string>& resultVector) {
            const int rows = static_cast<int>(board.size());
            const int columns = static_cast<int>(board[0].size());
            std::vector<uint8_t> seen(rows*columns, 0);
            std::string wordSoFar;
            // Start search from every idx of board
            for(int i = 0; i < rows; i++) {
                for(int j = 0; j < columns; j++) {
                    const int charIdx = static_cast<unsigned char>(board[i][j]) - 'a';
                    if(m_root->next[charIdx]) {
                        seen[i * columns + j] = 1;
                        wordSoFar.push_back(board[i][j]);
                        if (findWordsHelper(m_root->next[charIdx].get(), board, i, j, seen, resultVector, wordSoFar)) {
                            // Pruning
                            m_root->next[charIdx].reset();
                        }
                        wordSoFar.pop_back();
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
        for(const auto& word : words) {
            trieObj.insertWord(word);
        }

        std::vector<std::string> resultVector;
        resultVector.reserve(words.size());

        trieObj.accumulateWordsInBoard(board, resultVector);

        return resultVector;
    }
};