struct TrieNode {
    std::array<std::unique_ptr<TrieNode>, 26> next{};
    bool isEndOfWord = false;
};
class Trie {
private:
    std::unique_ptr<TrieNode> m_root;

    const TrieNode* findNode(std::string_view word) const {
        const TrieNode* current = m_root.get();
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

    Trie (Trie&&) = default;
    Trie& operator=(Trie&&) = default;
    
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
        const TrieNode* lastNode = findNode(word);
        return lastNode ? lastNode->isEndOfWord : false;
    }
    
    bool startsWith(std::string_view prefix) const {
        const TrieNode* lastNode = findNode(prefix);
        return (lastNode != nullptr);
    }

    ~Trie() {
        std::vector<std::unique_ptr<TrieNode>> trieStack;
        if(m_root) trieStack.push_back(std::move(m_root));

        while(!trieStack.empty()) {
            auto current = std::move(trieStack.back()); trieStack.pop_back();
            for(std::size_t i = 0; i < current->next.size(); i++) {
                if(current->next[i]) trieStack.push_back(std::move(current->next[i]));
            }
        }
    }
};