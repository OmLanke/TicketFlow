#pragma once
#include <string>
#include <optional>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

struct PriceRequest {
    std::string eventId;
    std::string seatType;
    double basePrice{0.0};
    std::optional<std::string> couponCode;
    bool earlyBird{false};
    bool loyaltyMember{false};
    int quantity{1};

    static PriceRequest fromJson(const json& j) {
        PriceRequest req;
        req.eventId = j.value("eventId", "");
        req.seatType = j.value("seatType", "Standard");
        req.basePrice = j.value("basePrice", 0.0);
        if (j.contains("couponCode")) req.couponCode = j["couponCode"].get<std::string>();
        req.earlyBird = j.value("earlyBird", false);
        req.loyaltyMember = j.value("loyaltyMember", false);
        req.quantity = j.value("quantity", 1);
        return req;
    }

    json toJson() const {
        json j;
        j["eventId"] = eventId;
        j["seatType"] = seatType;
        j["basePrice"] = basePrice;
        if (couponCode) j["couponCode"] = *couponCode;
        j["earlyBird"] = earlyBird;
        j["loyaltyMember"] = loyaltyMember;
        j["quantity"] = quantity;
        return j;
    }
};
