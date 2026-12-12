class MinStack {
private:
    struct MinValPair {
        int min;
        int val;
    };
    std::stack<MinValPair> m_minStack;
public:
    MinStack() {
        
    }
    
    void push(int value) {
        int minVal = m_minStack.empty() ? value : std::min(m_minStack.top().min, value);
        m_minStack.emplace(minVal, value);
    }
    
    void pop() {
        m_minStack.pop();
    }
    
    int top() {
        return m_minStack.top().val;
    }
    
    int getMin() {
        return m_minStack.top().min;
    }
};