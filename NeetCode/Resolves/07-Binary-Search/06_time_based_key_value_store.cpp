class TimeMap {
private:
    using TimestampStringPair = std::pair<int, std::string>;
    std::unordered_map<std::string, std::vector<TimestampStringPair>> m_keyValueMap;
public:
    TimeMap() {
        
    }
    
    void set(const std::string& key, const std::string& value, int timestamp) {
        m_keyValueMap[key].emplace_back(timestamp, value);
    }
    
    std::string get(const std::string& key, int timestamp) const {
        if(auto it = m_keyValueMap.find(key); it != m_keyValueMap.end()) {
            // Constraint: (current <= target)
            // [1, 2, 3, 5]
            // target: 3 -> [T, T, T, F]
            // target: 4 -> [T, T, T, F]
            // True Constraint -> Move right -> Update left
            // False Constraint -> Move left -> Update right
            // right -> last value that made constraint true
            // left -> first value that made constraint false
            // Needed: Last value that made constraint true

            const int n = static_cast<int>(it->second.size());
            if(timestamp >= it->second.back().first) return it->second.back().second;
            if(timestamp < it->second.front().first) return "";
            int left = 0;
            int right = n - 1;

            while(left <= right) {
                const int mid = left + (right - left) / 2;

                if(it->second[mid].first <= timestamp) {
                    left = mid + 1;
                } else {
                    right = mid - 1;
                }
            }
            return (right >= 0) ? it->second[right].second : "";
        }
        return "";
    }
};