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

                if(searchVector[mid].first > timestamp) {
                    right = mid - 1;
                } else {
                    left = mid + 1;
                }
            }

            // First value to match or first value greater than timestamp (!(current > timestamp))
            return (right >= 0) ? searchVector[right].second : "";
            // return (left < n) ? searchVector[left].second : "";
        }
        return "";
    }
};