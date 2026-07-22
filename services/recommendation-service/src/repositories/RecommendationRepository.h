#pragma once
#include "../models/Event.h"
#include "../models/UserProfile.h"
#include "../models/Interaction.h"
#include <drogon/orm/DbClient.h>
#include <optional>
#include <vector>
#include <memory>
#include <string>

class RecommendationRepository {
public:
    explicit RecommendationRepository(const std::string& connectionString);

    void saveEvent(const Event& event);
    void updateEvent(const Event& event);
    std::optional<Event> getEvent(const std::string& eventId);
    std::vector<Event> getAllEvents();

    void saveUserProfile(const UserProfile& profile);
    std::optional<UserProfile> getUserProfile(const std::string& userId);

    void saveInteraction(const Interaction& interaction);
    std::vector<Interaction> getInteractionsByUser(const std::string& userId);
    std::vector<Interaction> getInteractionsByEvent(const std::string& eventId, int limit = 100);
    std::vector<Interaction> getAllInteractions(int limit = 10000);
    std::vector<Interaction> getRecentInteractions();

    void updatePopularityScore(const std::string& eventId, double score);
    void cacheRecommendation(const std::string& userId, const std::string& json, int ttlSeconds);
    std::optional<std::string> getCachedRecommendation(const std::string& userId);
    void invalidateCache(const std::string& userId);

private:
    std::shared_ptr<drogon::orm::DbClient> dbClient_;
    void createTables();
};
