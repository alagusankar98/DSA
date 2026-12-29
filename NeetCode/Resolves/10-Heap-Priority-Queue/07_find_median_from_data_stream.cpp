class MedianFinder {
private:
    std::priority_queue<int, std::vector<int>, std::greater<int>> m_minHeap;
    std::priority_queue<int, std::vector<int>, std::less<int>> m_maxHeap;
public:
    MedianFinder() {}
    
    void addNum(int num) {
        if(m_minHeap.empty()) {
            m_minHeap.emplace(num);
            return;
        }

        if(num > m_minHeap.top()) {
            m_minHeap.emplace(num);
        } else {
            m_maxHeap.emplace(num);
        }

        if(m_maxHeap.size() > m_minHeap.size()) {
            // Transfer from max to min
            m_minHeap.emplace(m_maxHeap.top());
            m_maxHeap.pop();
        } else if(m_minHeap.size() > (m_maxHeap.size() + 1)) {
            // Transfer from min to max
            m_maxHeap.emplace(m_minHeap.top());
            m_minHeap.pop();
        }
    }
    
    double findMedian() const {
        assert(!m_minHeap.empty());

        if(m_minHeap.size() == m_maxHeap.size()) {
            // Even size
            return (static_cast<double>(m_minHeap.top()) + m_maxHeap.top()) / 2;
        } else {
            return static_cast<double>(m_minHeap.top());
        }
    }
};