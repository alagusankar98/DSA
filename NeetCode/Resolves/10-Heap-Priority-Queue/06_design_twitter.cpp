class Twitter {
private:
    using TimeTweetIdPair = std::pair<std::size_t, int>;
    std::unordered_map<int, std::unordered_set<int>> m_followeesMap;
    std::unordered_map<int, std::vector<TimeTweetIdPair>> m_tweetVectorMap;
    const std::size_t m_maxTweets;
    std::size_t m_time;
public:
    Twitter() : m_followeesMap({}), m_tweetVectorMap({}), m_maxTweets(10), m_time(0) {}
    
    void postTweet(int userId, int tweetId) {
        m_tweetVectorMap[userId].emplace_back(m_time, tweetId);
        m_time++;
    }
    
    std::vector<int> getNewsFeed(int userId) const {
        struct TweetContext {
            std::size_t time;
            int authorId;
            int tweetId;
            int idxFromEnd;
        };
        auto TweetContextCompareLess = [](const TweetContext& a, const TweetContext& b) {
            return a.time < b.time;
        };
        std::priority_queue<TweetContext, std::vector<TweetContext>, decltype(TweetContextCompareLess)> maxHeap(TweetContextCompareLess);

        auto InsertTweetToHeap = [&maxHeap, this](const int authorId, const int idxFromEnd) {
            if(auto it = m_tweetVectorMap.find(authorId); it != m_tweetVectorMap.end()) {
                const int idxFromStart = static_cast<int>(it->second.size()) - idxFromEnd - 1;
                if(idxFromStart >= 0) {
                    const std::size_t time = it->second[idxFromStart].first;
                    const int tweetId = it->second[idxFromStart].second;
                    maxHeap.emplace(time, authorId, tweetId, idxFromEnd);
                }
            }
        };

        // Insert Latests User Tweets
        InsertTweetToHeap(userId, 0);

        // Insert Latest tweets of users who userId is following
        if(auto it = m_followeesMap.find(userId); it != m_followeesMap.end()) {
            for(const int followeeId : it->second) {
                InsertTweetToHeap(followeeId, 0);
            }
        }

        // Gather latest tweets upto maxTweets
        std::vector<int> tweetList;
        tweetList.reserve(m_maxTweets);
        while(!maxHeap.empty() && (tweetList.size() < m_maxTweets)) {
            const auto [_, authorId, tweetId, currentIdx] = maxHeap.top(); maxHeap.pop();
            tweetList.push_back(tweetId);

            // Push next in line tweet of authorId to maxHeap
            InsertTweetToHeap(authorId, currentIdx + 1);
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