#pragma once
#include <string>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

struct PriceBreakdown {
    double basePrice{0.0};
    double demandMultiplier{1.0};
    double timeMultiplier{1.0};
    double seatMultiplier{1.0};
    double popularityMultiplier{1.0};
    double discount{0.0};
    double tax{0.0};
    double subtotal{0.0};
    double finalPrice{0.0};

    json toJson() const {
        return {
            {"basePrice", basePrice},
            {"demandMultiplier", demandMultiplier},
            {"timeMultiplier", timeMultiplier},
            {"seatMultiplier", seatMultiplier},
            {"popularityMultiplier", popularityMultiplier},
            {"discount", discount},
            {"tax", tax},
            {"subtotal", subtotal},
            {"finalPrice", finalPrice}
        };
    }
};

struct PriceResponse {
    std::string eventId;
    std::string seatType;
    PriceBreakdown breakdown;
    std::string currency{"USD"};
    std::string calculatedAt;

    json toJson() const {
        return {
            {"eventId", eventId},
            {"seatType", seatType},
            {"breakdown", breakdown.toJson()},
            {"currency", currency},
            {"calculatedAt", calculatedAt}
        };
    }
};
