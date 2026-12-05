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
        Node* nextNode = node->next;
        Node* prevNode = node->prev;
        prevNode->next = nextNode;
        nextNode->prev = prevNode;
    }

    void insertAtHead(Node* node) {
        Node* nextNode = dummyHead_->next;
        dummyHead_->next = node;
        nextNode->prev = node;
        node->prev = dummyHead_;
        node->next = nextNode;
    }

    Node* evictIfFullOrReturnTail() {
        if(nodeMap_.size() != maxSize_) return nullptr;

        Node* tailNode = dummyTail_->prev;
        removeNode(tailNode);
        nodeMap_.erase(tailNode->key);
        return tailNode;
    }
public:
    LRUCache(int capacity) {
        assert(capacity != 0);
        dummyHead_ = new Node();
        dummyTail_ = new Node();
        dummyHead_->next = dummyTail_;
        dummyTail_->prev = dummyHead_;
        maxSize_ = static_cast<int>(capacity);
        nodeMap_.reserve(maxSize_);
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
            Node* newNode = evictIfFullOrReturnTail();
            if(!newNode) newNode = new Node();
            newNode->val = value;
            newNode->key = key;
            nodeMap_[newNode->key] = newNode;
            insertAtHead(newNode);
        }
        
    }

    ~LRUCache(){
        Node* current = dummyHead_;

        while(current) {
            Node* nodeToDelete = current;
            current = current->next;
            delete nodeToDelete;
        }
    }
};