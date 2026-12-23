class MedianFinder {
private:
    std::priority_queue<int, std::vector<int>, std::less<int>> m_maxHeap; // Keeps the extra element
    std::priority_queue<int, std::vector<int>, std::greater<int>> m_minHeap;
    // [ (m_maxHeap..... top), (top, .... m_minHeap)]
public:
    MedianFinder() {
        
    }
    
    void addNum(int num) {
        if(m_maxHeap.empty()) {
            m_maxHeap.emplace(num);
            return;
        }
        
        if(num > m_maxHeap.top()) {
            m_minHeap.emplace(num);
        } else {
            m_maxHeap.emplace(num);
        }

        if(m_maxHeap.size() > (m_minHeap.size() + 1)) {
            m_minHeap.emplace(m_maxHeap.top());
            m_maxHeap.pop();
        } else if(m_minHeap.size() > m_maxHeap.size()) {
            m_maxHeap.emplace(m_minHeap.top());
            m_minHeap.pop();
        }
    }
    
    double findMedian() const {
        assert(!m_maxHeap.empty());
        if(m_minHeap.size() == m_maxHeap.size()) {
            // Even count
            return (static_cast<double>(m_minHeap.top()) + m_maxHeap.top()) / 2;
        } else {
            // Odd count
            return static_cast<double>(m_maxHeap.top());
        }
    }
};