class Twitter {
private:
    using TimeTweetPair = std::pair<std::size_t, int>;
    std::unordered_map<int, std::unordered_set<int>> m_followeesMap;
    std::unordered_map<int, std::vector<TimeTweetPair>> m_tweetVectorMap;
    std::size_t m_time;
    const std::size_t m_maxTweets;
public:
    Twitter() : m_followeesMap({}), m_tweetVectorMap({}), m_time(0), m_maxTweets(10) {}
    
    void postTweet(int userId, int tweetId) {
        m_tweetVectorMap[userId].emplace_back(m_time, tweetId);
        m_time++;
    }
    
    std::vector<int> getNewsFeed(int userId) const {
        // Query latest tweet from all relevant user list
        struct UserContext {
            std::size_t time;
            int authorId;
            int tweetId;
            int idxFromEnd;
        };
        auto UserContextCompareLess = [](const UserContext& a, const UserContext& b) {
            return a.time < b.time;
        };

        std::priority_queue<UserContext, std::vector<UserContext>, decltype(UserContextCompareLess)> maxHeap(UserContextCompareLess);

        // Lambda to insert user's tweet to maxHeap
        auto InsertTweetFromUser = [&maxHeap, this](const int user, const int idxFromEnd) {
            if(auto it = m_tweetVectorMap.find(user); it != m_tweetVectorMap.end()) {
                // Get tweet for idx for user
                const int idxFromStart = static_cast<int>(it->second.size()) - idxFromEnd - 1;
                if(idxFromStart >= 0) {
                    const std::size_t currentTweetTime = it->second[idxFromStart].first;
                    const int currentTweetId = it->second[idxFromStart].second;
                    maxHeap.emplace(currentTweetTime, user, currentTweetId, idxFromEnd);
                }
            }
        };
        
        // Collect userIds to query tweets for (user + followees)
        InsertTweetFromUser(userId, 0);
        if(auto it = m_followeesMap.find(userId); it != m_followeesMap.end()) {
            for(const int followeeId : it->second) {
                InsertTweetFromUser(followeeId, 0);
            }
        }

        std::vector<int> tweetList;
        tweetList.reserve(m_maxTweets);
        while(!maxHeap.empty() && (tweetList.size() < m_maxTweets)) {
            auto [_, authorId, tweetId, idxFromEnd] = maxHeap.top(); maxHeap.pop();
            tweetList.push_back(tweetId);

            // More tweets from this userId, if still exists
            InsertTweetFromUser(authorId, idxFromEnd + 1);
        }

        return tweetList;
    }
    
    void follow(int followerId, int followeeId) {
        if(followerId != followeeId) m_followeesMap[followerId].insert(followeeId);
    }
    
    void unfollow(int followerId, int followeeId) {
        if(auto it = m_followeesMap.find(followerId); it != m_followeesMap.end()) {
            it->second.erase(followeeId);
        }
    }
};