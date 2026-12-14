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
            auto const& searchVector = it->second;
            const int n = static_cast<int>(searchVector.size());
            int left = 0;
            int right = n - 1;

            // Target: 4 : [1, 2, 4, 5] -> [1, 2, T, 5] -> [F, F, T, T]
            // Target: 3 : [1, 2, 4, 5] -> [1, T, 4, 5] -> [F, T, T, T]
            // Target: 6 : [1, 2, 4, 5] -> [1, 2, 4, 5] -> [T, T, T, T]
            // Target: 0 : [1, 2, 4, 5] -> [F, F, F, F]
            
            while(left <= right) {
                const int mid = left + (right - left) / 2;

                if(searchVector[mid].first == timestamp) {
                    return searchVector[mid].second;
                } else if (searchVector[mid].first > timestamp) {
                    right = mid - 1;
                } else {
                    left = mid + 1;
                }
            }

            return (left >= 0) ? searchVector[left].second : "";
        }

        return "";
    }
};