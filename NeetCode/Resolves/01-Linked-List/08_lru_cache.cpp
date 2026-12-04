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
    Node* dummyHead_;
    Node* dummyTail_;
    std::size_t maxSize_;
    std::unordered_map<int, Node*> nodeMap_;

    void removeNode(Node* node) {
        Node* prevNode = node->prev;
        Node* nextNode = node->next;
        prevNode->next = nextNode;
        nextNode->prev = prevNode;
    }

    void insertAtHead(Node* node) {
        Node* nextNode = dummyHead_->next;
        node->prev = dummyHead_;
        node->next = nextNode;
        dummyHead_->next = node;
        nextNode->prev = node;
    }

    Node* evictNodeIfFullOrReturnTail() {
        if(nodeMap_.size() != maxSize_) return nullptr;

        Node* node = dummyTail_->prev;
        removeNode(node);
        nodeMap_.erase(node->key);
        return node;
    }

public:
    LRUCache(int capacity) {
        assert(capacity != 0);
        dummyHead_ = new Node();
        dummyTail_ = new Node();
        dummyHead_->next = dummyTail_;
        dummyTail_->prev = dummyHead_;
        maxSize_ = static_cast<std::size_t>(capacity);
    }

    LRUCache (const LRUCache&) = delete;
    LRUCache& operator=(const LRUCache&) = delete;
    
    int get(int key) {
        int returnVal = -1;
        if(auto it = nodeMap_.find(key); it != nodeMap_.end()){
            returnVal = it->second->val;
            removeNode(it->second);
            insertAtHead(it->second);
        }

        return returnVal;
    }
    
    void put(int key, int value) {
        if(auto it = nodeMap_.find(key); it != nodeMap_.end()){
            it->second->val = value;
            removeNode(it->second);
            insertAtHead(it->second);
        } else {
            Node* newNode = evictNodeIfFullOrReturnTail();
            if(!newNode) newNode = new Node();
            newNode->key = key;
            newNode->val = value;
            nodeMap_[key] = newNode;
            insertAtHead(newNode);
        }
    }

    ~LRUCache() {
        Node* current = dummyHead_;

        while(current) {
            Node* nodeToDelete = current;
            current = current->next;
            delete nodeToDelete;
        }
    }
};