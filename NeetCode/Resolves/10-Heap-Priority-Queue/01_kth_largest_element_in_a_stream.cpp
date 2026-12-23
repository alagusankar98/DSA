class KthLargest {
private:
    std::priority_queue<int, std::vector<int>, std::greater<int>> m_minHeap;
    std::size_t m_maxSize;
public:
    KthLargest(int k, std::vector<int>& nums) : m_minHeap(nums.begin(), nums.end()), m_maxSize(static_cast<std::size_t>(k)) {
        while(!m_minHeap.empty() && m_minHeap.size() > m_maxSize) {
            m_minHeap.pop();
        }
    }
    
    int add(int val) {
        if(m_minHeap.size() < m_maxSize) {
            m_minHeap.emplace(val);
        } else if (m_minHeap.top() < val) {
            m_minHeap.pop();
            m_minHeap.emplace(val);
        }
        return m_minHeap.top();
    }
};