struct TrieNode {
    std::array<std::unique_ptr<TrieNode>, 26> next{};
    bool isEndOfWord = false;
};
class WordDictionary {
private:
    std::unique_ptr<TrieNode> m_root;

    bool recursiveSearch(const TrieNode* node, const char* begin, const char* end) const {
        if(!node) return false;
        if(begin == end) return node->isEndOfWord;

        if(*begin == '.') {
            for(const auto& current : node->next) {
                if(current && recursiveSearch(current.get(), begin + 1, end)) return true;
            }
        } else {
            return recursiveSearch(node->next[letterIndex(*begin)].get(), begin + 1, end);
        }
        return false;
    }

    static int letterIndex(unsigned char c) {
        assert(std::islower(c));
        return c - 'a';
    }
public:
    WordDictionary() {
        m_root = std::make_unique<TrieNode>();
    }

    WordDictionary (WordDictionary&&) = default;
    WordDictionary& operator=(WordDictionary&&) = default;
    
    void addWord(std::string_view word) {
        TrieNode* current = m_root.get();
        for(const unsigned char c : word) {
            const int charIdx = letterIndex(c);
            if(!current->next[charIdx]) current->next[charIdx] = std::make_unique<TrieNode>();
            current = current->next[charIdx].get();
        }
        current->isEndOfWord = true;
    }
    
    bool search(std::string_view word) const {
        const char* begin = word.data();
        const char* end = begin + word.size();
        return recursiveSearch(m_root.get(), begin, end);
    }

    ~WordDictionary() {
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