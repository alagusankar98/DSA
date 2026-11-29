class Node {
    public:
        int key;
        int val;
        Node* next;
        Node* prev;

        Node() : key(-1), val(0), next(nullptr), prev(nullptr) {}
        Node(int key_, int val_) : key(key_), val(val_), next(nullptr), prev(nullptr) {}
};
class LRUCache {
private:
    int size_;
    int capacity_;
    Node* dummyHead_;
    Node* dummyTail_;
    std::unordered_map<int, Node*> nodeMap_;

    void moveToHead(Node* node) {
        Node* prevNode = node->prev;
        Node* nextNode = node->next;
        prevNode->next = nextNode;
        nextNode->prev = prevNode;
        size_--;
        addToHead(node);
    }

    void addToHead(Node* node) {
        Node* nextNode = dummyHead_->next;
        node->next = nextNode;
        node->prev = dummyHead_;
        dummyHead_->next = node;
        nextNode->prev = node;
        size_++;
    }

    void removeTailNode() {
        Node* nodeToDelete = dummyTail_->prev;
        Node* prevNode = nodeToDelete->prev;
        prevNode->next = dummyTail_;
        dummyTail_->prev = prevNode;
        nodeMap_.erase(nodeToDelete->key);
        delete nodeToDelete;
        size_--;
    }

public:
    LRUCache(int capacity) {
        assert(capacity != 0);
        dummyHead_ = new Node();
        dummyTail_ = new Node();
        dummyHead_->next = dummyTail_;
        dummyTail_->prev = dummyHead_;
        size_ = 0;
        capacity_ = capacity;
    }
    
    int get(int key) {
        if(auto it = nodeMap_.find(key); it != nodeMap_.end()) {
            int returnVal = it->second->val;
            moveToHead(it->second);
            return returnVal;
        }
        return -1;
    }
    
    void put(int key, int value) {
        if(auto it = nodeMap_.find(key); it != nodeMap_.end()) {
            it->second->val = value;
            moveToHead(it->second);
        } else {
            // Does not exist yet
            if(size_ == capacity_) removeTailNode();
            Node* newNode = new Node(key, value);
            addToHead(newNode);
            nodeMap_[key] = newNode;
        }
    }

    ~LRUCache() {
        Node* current = dummyHead_;

        while(current) {
            Node* nodeToDelete = current;
            current = current->next;
            delete nodeToDelete;
        }

        dummyHead_ = nullptr;
        dummyTail_ = nullptr;
    }
};