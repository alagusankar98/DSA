class Node {
    public:
        int key;
        int val;
        Node* prev;
        Node* next;

        Node() : key(-1), val(-1), prev(nullptr), next(nullptr) {}
        Node(int key_, int val_) : key(key_), val(val_), prev(nullptr), next(nullptr) {}
};

class LRUCache {
private:
    Node* m_dummyHead;
    Node* m_dummyTail;
    std::unordered_map<int, Node*> m_nodeMap;
    std::size_t m_maxSize;

    void insertAtHead(Node* node) {
        Node* nextNode = m_dummyHead->next;
        node->next = nextNode;
        node->prev = m_dummyHead;
        m_dummyHead->next = node;
        nextNode->prev = node;
    }

    void removeNode(Node* node) {
        Node* prevNode = node->prev;
        Node* nextNode = node->next;
        prevNode->next = nextNode;
        nextNode->prev = prevNode;
    }

    Node* evictTailIfFullAndReturnNode() {
        if(m_nodeMap.size() != m_maxSize) return nullptr;

        Node* nodeToRemove = m_dummyTail->prev;
        removeNode(nodeToRemove);
        m_nodeMap.erase(nodeToRemove->key);
        return nodeToRemove;
    }

public:
    LRUCache(int capacity) {
        assert(capacity != 0);
        m_dummyHead = new Node();
        m_dummyTail = new Node();
        m_dummyHead->next = m_dummyTail;
        m_dummyTail->prev = m_dummyHead;
        m_maxSize = static_cast<std::size_t>(capacity);
    }

    LRUCache (const LRUCache&) = delete;
    LRUCache& operator=(const LRUCache&) = delete;
    
    int get(int key) {
        int returnVal = -1;
        if(auto it = m_nodeMap.find(key); it != m_nodeMap.end()) {
            returnVal = it->second->val;
            removeNode(it->second);
            insertAtHead(it->second);
        }
        return returnVal;
    }
    
    void put(int key, int value) {
        if(auto it = m_nodeMap.find(key); it != m_nodeMap.end()) {
            it->second->val = value;
            removeNode(it->second);
            insertAtHead(it->second);
        } else {
            Node* newNode = evictTailIfFullAndReturnNode();
            if(!newNode) newNode = new Node();
            newNode->key = key;
            newNode->val = value;
            m_nodeMap[newNode->key] = newNode;
            insertAtHead(newNode);
        }
    }

    ~LRUCache() {
        Node* current = m_dummyHead;

        while(current) {
            Node* nodeToDelete = current;
            current = current->next;
            delete nodeToDelete;
        }
    }
};