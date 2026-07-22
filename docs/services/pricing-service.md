# Pricing Service

## Responsibility

The Pricing Service owns dynamic ticket pricing logic. It is called synchronously during booking creation (before the Kafka saga begins) to compute a price quote.

- Evaluates configurable pricing formulas based on event popularity, seat location, demand, and time-to-event.
- Maintains pricing rules and statistics in PostgreSQL.
- Publishes `ticketflow.pricing.calculated` for analytics.
- **Not** part of the async booking saga — pricing is a synchronous dependency of the booking creation endpoint.

## Technology Stack

| Component | Technology |
|---|---|
| Language | C++23 |
| Framework | Drogon |
| Database | PostgreSQL `ticketflow_pricing` |
| Kafka | librdkafka |
| Build | CMake 3.25 + vcpkg |
| Testing | GTest |
| Metrics | prometheus-cpp |
| Tracing | OpenTelemetry-cpp |
| Logging | spdlog |

## Endpoints

| Method | Path | Description |
|---|---|---|
| GET | `/health` | Health check |
| POST | `/api/pricing/quote` | Get a price quote for seats |
| GET | `/api/pricing/rules` | List active pricing rules |
