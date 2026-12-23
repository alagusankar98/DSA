struct TrieNode {
    std::array<TrieNode*, 26> val;
    bool isDone;

    TrieNode() : val(std::array<TrieNode*, 26>{}), isDone(false) {}
};
class Trie {
private:
    TrieNode* m_dummyHead;
public:
    Trie() {
        m_dummyHead = new TrieNode();
    }

    Trie(const Trie&) = delete;
    Trie& operator=(const Trie&) = delete;
    
    void insert(std::string_view word) {
        if(word.empty()) return;

        TrieNode* current = m_dummyHead;
        
        for(const unsigned char c : word) {
            const int currentIdx = c - 'a';
            current->val[currentIdx] = current->val[currentIdx] ? current->val[currentIdx] : new TrieNode();
            current = current->val[currentIdx];
        }
        current->isDone = true;
    }
    
    bool search(std::string_view word) {
        TrieNode* current = m_dummyHead;
        for(const unsigned char c : word) {
            const int currentIdx = c - 'a';
            if(!current->val[currentIdx]) return false;
            current = current->val[currentIdx];
        }
        return current->isDone;
    }
    
    bool startsWith(std::string_view prefix) {
        TrieNode* current = m_dummyHead;
        for(const unsigned char c : prefix) {
            const int currentIdx = c - 'a';
            if(!current->val[currentIdx]) return false;
            current = current->val[currentIdx];
        }
        return true;
    }

    void trieDeleter(TrieNode* node) {
        if(!node) return;

        for(std::size_t i = 0; i < node->val.size(); i++) {
            if(node->val[i]) trieDeleter(node->val[i]);
            delete node->val[i];
        }
    }

    ~Trie() {
        trieDeleter(m_dummyHead);
        delete m_dummyHead;
    }
};