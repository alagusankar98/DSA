class TimeMap {
private:
    using TimeStampStringPair = std::pair<int, std::string>;
    std::unordered_map<std::string, std::vector<TimeStampStringPair>> m_keyValueMap;
public:
    TimeMap() {
        
    }
    
    void set(const std::string& key, const std::string& value, int timestamp) {
        m_keyValueMap[key].emplace_back(timestamp, value);
    }
    
    std::string get(const std::string& key, int timestamp) {
        if(auto it = m_keyValueMap.find(key); it != m_keyValueMap.end()) {
            auto& searchVector = it->second;
            const int n = static_cast<int>(searchVector.size());
            int left = 0;
            int right = n - 1;

            while(left <= right) {
                const int mid = left + (right - left) / 2;
                const int currentVal = searchVector[mid].first;

                if(currentVal == timestamp) return searchVector[mid].second;

                if(currentVal < timestamp) {
                    left = mid + 1;
                } else {
                    right = mid - 1;
                }
            }

            // right : [-1, n - 1], left: [0, n]
            // Question: If above high value, return val[n-1], If below low value, return ""
            return (right >= 0) ? searchVector[right].second : "";
        }
        return "";
    }
};