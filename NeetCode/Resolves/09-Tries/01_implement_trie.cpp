struct TrieNode {
    std::array<std::unique_ptr<TrieNode>, 26> next{};
    bool isEndOfWord = false;
};
class Trie {
private:
    std::unique_ptr<TrieNode> m_root;

    TrieNode* findNode(std::string_view word) const {
        TrieNode* current = m_root.get();
        for(const unsigned char c : word) {
            assert(std::islower(c));
            const int currentIdx = c - 'a';
            if(!current->next[currentIdx]) return nullptr;
            current = current->next[currentIdx].get();
        }
        return current;
    }
public:
    Trie() {
        m_root = std::make_unique<TrieNode>();
    }
    
    void insert(std::string_view word) {
        if(word.empty()) return;
        TrieNode* current = m_root.get();
        for(const unsigned char c : word) {
            assert(std::islower(c));
            const int currentIdx = c - 'a';
            if(!current->next[currentIdx]) current->next[currentIdx] = std::make_unique<TrieNode>();
            current = current->next[currentIdx].get();
        }
        current->isEndOfWord = true;
    }
    
    bool search(std::string_view word) const {
        TrieNode* lastNode = findNode(word);
        return lastNode ? lastNode->isEndOfWord : false;
    }
    
    bool startsWith(std::string_view prefix) const {
        TrieNode* lastNode = findNode(prefix);
        return (lastNode != nullptr);
    }

    ~Trie() {}
};