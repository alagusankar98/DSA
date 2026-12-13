class MinStack {
private:
    struct MinValPair {
        int min;
        int val;
    };
    std::vector<MinValPair> m_minStack;
public:
    MinStack() {
        m_minStack.reserve(30000);
    }
    
    void push(int value) {
        int minVal = (m_minStack.empty()) ? value : std::min(value, m_minStack.back().min);
        m_minStack.emplace_back(minVal, value);
    }
    
    void pop() {
        m_minStack.pop_back();
    }
    
    int top() {
        return m_minStack.back().val;
    }
    
    int getMin() {
        return m_minStack.back().min;
    }
};