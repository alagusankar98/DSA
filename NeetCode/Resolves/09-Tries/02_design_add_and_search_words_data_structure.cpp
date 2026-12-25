struct TrieNode {
    std::array<std::unique_ptr<TrieNode>, 26> next{};
    bool isEndOfWord = false;
};

class WordDictionary {
private:
    std::unique_ptr<TrieNode> m_root;

    bool searchHelper(const TrieNode* current, const char* begin, const char* end) const {
        if(begin >= end) return current ? current->isEndOfWord : false;
        if(!current) return false;

        if(*begin == '.') {
            // Check for any match in any character
            for(const auto& node : current->next) {
                if(searchHelper(node.get(), begin + 1, end)) return true;
            }
        } else {
            const int charIdx = static_cast<unsigned char>(*begin) - 'a';
            assert(charIdx >= 0 && charIdx < 26);
            return searchHelper(current->next[charIdx].get(), begin + 1, end);
        }

        return false;
    }
public:
    WordDictionary() {
        m_root = std::make_unique<TrieNode>();
    }

    WordDictionary(WordDictionary&& ) = default;
    WordDictionary& operator=(WordDictionary&& ) = default;
    
    void addWord(std::string_view word) {
        TrieNode* current = m_root.get();
        for(const unsigned char c : word) {
            assert(std::islower(c));
            const int charIdx = c - 'a';
            if(!current->next[charIdx]) current->next[charIdx] = std::make_unique<TrieNode>();
            current = current->next[charIdx].get();
        }
        current->isEndOfWord = true;
    }
    
    bool search(std::string_view word) const {
        const char* begin = word.data();
        const char* end = begin + word.size();

        return searchHelper(m_root.get(), begin, end);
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