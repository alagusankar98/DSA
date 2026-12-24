class KthLargest {
private:
    std::priority_queue<int, std::vector<int>, std::greater<int>> m_minHeap;
    std::size_t m_maxSize;
public:
    KthLargest(int k, const std::vector<int>& nums) : m_minHeap(nums.begin(), nums.end()), m_maxSize(static_cast<std::size_t>(k)) {
        // Trim Heap to a size of k
        while(m_minHeap.size() > m_maxSize) m_minHeap.pop();
    }
    
    int add(int val) {
        if(m_minHeap.size() < m_maxSize) {
            m_minHeap.emplace(val);
        } else if(val > m_minHeap.top()) {
            m_minHeap.pop();
            m_minHeap.emplace(val);
        }
        return m_minHeap.top();
    }
};