class MinStack {
private:
    struct MinVal {
        int min;
        int val;
    };
    std::vector<MinVal> m_minStack;
public:
    MinStack() {
        m_minStack.reserve(30000);
    }
    
    void push(int value) {
        int minVal = m_minStack.empty() ? value : std::min(m_minStack.back().min, value);
        m_minStack.emplace_back(minVal, value);
    }
    
    void pop() {
        assert(!m_minStack.empty());
        m_minStack.pop_back();
    }
    
    int top() {
        assert(!m_minStack.empty());
        return m_minStack.back().val;
    }
    
    int getMin() {
        assert(!m_minStack.empty());
        return m_minStack.back().min;
    }
};