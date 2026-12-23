class MedianFinder {
private:
    std::priority_queue<int, std::vector<int>, std::less<int>> maxHeap; // Keeps the extra element
    std::priority_queue<int, std::vector<int>, std::greater<int>> minHeap;
    // [ (maxHeap..... top), (top, .... minHeap)]
public:
    MedianFinder() {
        
    }
    
    void addNum(int num) {
        if(maxHeap.empty()) {
            maxHeap.emplace(num);
        } else if(minHeap.empty()) {
            minHeap.emplace(num);
        } else if(num > minHeap.top()) {
            minHeap.emplace(num);
        } else {
            maxHeap.emplace(num);
        }

        while(!minHeap.empty() && !maxHeap.empty() && minHeap.top() < maxHeap.top()) {
            // Transfer from maxHeap to minHeap
            minHeap.emplace(maxHeap.top());
            maxHeap.pop();
        }

        while(minHeap.size() > maxHeap.size()) {
            maxHeap.emplace(minHeap.top());
            minHeap.pop();
        }

        while(maxHeap.size() > (minHeap.size() + 1)) {
            minHeap.emplace(maxHeap.top());
            maxHeap.pop();
        }
    }
    
    double findMedian() {
        if(minHeap.size() == maxHeap.size()) {
            // Even count
            return (static_cast<double>(minHeap.top()) + maxHeap.top()) / 2;
        } else {
            // Odd count
            return static_cast<double>(maxHeap.top());
        }
    }
};