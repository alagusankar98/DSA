class TimeMap {
private:
    using TimeStampStringPair = std::pair<int, std::string>;
    std::unordered_map<std::string, std::vector<TimeStampStringPair>> m_keyValueMap;
public:
    TimeMap() {}
    
    void set(const std::string& key, const std::string& value, int timestamp) {
        m_keyValueMap[key].emplace_back(timestamp, value);
    }
    
    std::string get(const std::string& key, int timestamp) const {
        if(auto it = m_keyValueMap.find(key); it != m_keyValueMap.end()) {
            auto& searchVector = it->second;
            const int n = static_cast<int>(searchVector.size());
            int left = 0;
            int right = n - 1;

            while(left <= right) {
                const int mid = left + (right - left) / 2;

                if(searchVector[mid].first == timestamp){
                    return searchVector[mid].second;
                } else if(searchVector[mid].first > timestamp) {
                    right = mid - 1;
                } else {
                    left = mid + 1;
                }
            }

            // Convergence: left -> [0, n] & right -> [-1, n - 1]
            // Need: if (timestamp > last) -> return (n - 1)
            // if (timestamp < first) -> return ""
            // Passing criteria: Check right
            return (right >= 0) ? searchVector[right].second : "";
        }
        return "";
    }
};