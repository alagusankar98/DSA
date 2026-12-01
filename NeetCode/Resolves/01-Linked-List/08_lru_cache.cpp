class Node {
    public:
        int key;
        int val;
        Node* next;
        Node* prev;

        Node() : key(-1), val(-1), next(nullptr), prev(nullptr) {}
        Node(int key_, int val_) : key(key_), val(val_), next(nullptr), prev(nullptr) {}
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

    void addToHead(Node* node) {
        Node* nextNode = dummyHead_->next;
        node->prev = dummyHead_;
        node->next = nextNode;
        nextNode->prev = node;
        dummyHead_->next = node;
    }

    Node* evictIfFullAndReturnNode() {
        if(nodeMap_.size() != maxSize_) return nullptr;
        Node* nodeToRemove = dummyTail_->prev;
        removeNode(nodeToRemove);
        nodeMap_.erase(nodeToRemove->key);
        return nodeToRemove;
    }
public:
    LRUCache(int capacity) {
        assert(capacity != 0);
        maxSize_ = static_cast<std::size_t>(capacity);
        dummyHead_ = new Node();
        dummyTail_ = new Node();
        dummyHead_->next = dummyTail_;
        dummyTail_->prev = dummyHead_;
    }

    LRUCache (const LRUCache&) = delete;
    LRUCache operator=(const LRUCache&) = delete;
    
    int get(int key) {
        int returnVal = -1;
        if(auto it = nodeMap_.find(key); it != nodeMap_.end()) {
            returnVal = it->second->val;
            removeNode(it->second);
            addToHead(it->second);
        }
        return returnVal;
    }
    
    void put(int key, int value) {
        if(auto it = nodeMap_.find(key); it != nodeMap_.end()) {
            it->second->val = value;
            removeNode(it->second);
            addToHead(it->second);
        } else {
            Node* node = evictIfFullAndReturnNode();
            if(!node) node = new Node();
            node->key = key;
            node->val = value;
            addToHead(node);
            nodeMap_[node->key] = node;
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