#pragma once
#include "../algorithms/HybridRanker.h"
#include "../algorithms/PopularityRanker.h"
#include "../services/ContentBasedFilter.h"
#include "../services/CollaborativeFilter.h"
#include "../repositories/RecommendationRepository.h"
#include "../models/Event.h"
#include "../models/UserProfile.h"
#include "../models/Interaction.h"
#include "../models/Recommendation.h"
#include "../config/Config.h"
#include <memory>
#include <string>
#include <vector>

class RecommendationService {
public:
    RecommendationService(std::shared_ptr<RecommendationRepository> repo);

    RecommendationList getPersonalizedRecommendations(const std::string& userId, size_t limit = 20);
    RecommendationList getTrendingRecommendations(size_t limit = 20);
    RecommendationList getSimilarEvents(const std::string& eventId, size_t limit = 10);

    void handleEventCreated(const json& eventData);
    void handleBookingConfirmed(const json& eventData);
    void handleSearchPerformed(const json& eventData);
    void handleUserRegistered(const json& eventData);

    void rebuildModels();

private:
    std::shared_ptr<RecommendationRepository> repo_;
    std::unique_ptr<ContentBasedFilter> contentFilter_;
    std::unique_ptr<CollaborativeFilter> collabFilter_;
    std::unique_ptr<PopularityRanker> popularityRanker_;
    std::unique_ptr<HybridRanker> hybridRanker_;

    UserProfile buildProfile(const std::string& userId);
    std::vector<Event> loadActiveEvents();
    std::vector<Interaction> loadAllInteractions();
    bool isPersonalized(const std::string& userId);
};
