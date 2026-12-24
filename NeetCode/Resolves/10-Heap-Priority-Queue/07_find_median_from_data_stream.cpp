class MedianFinder {
private:
    std::priority_queue<int, std::vector<int>, std::less<int>> m_maxHeap; // Contains extra element
    std::priority_queue<int, std::vector<int>, std::greater<int>> m_minHeap;
public:
    MedianFinder() {
        
    }
    
    void addNum(int num) {
        if(m_maxHeap.empty()) {
            m_maxHeap.emplace(num);
            return;
        }

        if(num > m_maxHeap.top()) {
            // Place right
            m_minHeap.emplace(num);
        } else {
            // Place left
            m_maxHeap.emplace(num);
        }

        // Rebalance
        if(m_minHeap.size() > m_maxHeap.size()) {
            // Move one element from right to left
            m_maxHeap.emplace(m_minHeap.top());
            m_minHeap.pop();
        } else if(m_maxHeap.size() > (m_minHeap.size() + 1)) {
            // Move one element from left to right
            m_minHeap.emplace(m_maxHeap.top());
            m_maxHeap.pop();
        }
    }
    
    double findMedian() const {
        assert(!m_maxHeap.empty());
        if(m_maxHeap.size() == m_minHeap.size()) {
            return (static_cast<double>(m_maxHeap.top()) + m_minHeap.top()) / 2;
        } else {
            return static_cast<double>(m_maxHeap.top());
        }
    }
};