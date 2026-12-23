struct TrieNode {
    std::array<TrieNode*, 26> next{};
    bool isEndOfWord = false;
};
class Trie {
private:
    TrieNode* m_root;

    TrieNode* findNode(std::string_view word) const {
        TrieNode* current = m_root;
        for(const unsigned char c : word) {
            const int currentIdx = c - 'a';
            if(!current->next[currentIdx]) return nullptr;
            current = current->next[currentIdx];
        }
        return current;
    }
public:
    Trie() {
        m_root = new TrieNode();
    }

    Trie(const Trie&) = delete;
    Trie& operator=(const Trie&) = delete;
    
    void insert(std::string_view word) {
        if(word.empty()) return;
        TrieNode* current = m_root;
        for(const unsigned char c : word) {
            const int currentIdx = c - 'a';
            if(!current->next[currentIdx]) current->next[currentIdx] = new TrieNode();
            current = current->next[currentIdx];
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

    ~Trie() {
        std::vector<TrieNode*> trieStack;
        trieStack.push_back(m_root);

        while(!trieStack.empty()) {
            TrieNode* current = trieStack.back(); trieStack.pop_back();
            for(std::size_t i = 0; i < current->next.size(); i++) {
                if(current->next[i]) trieStack.push_back(current->next[i]);
            }
            delete current;
        }
    }
};