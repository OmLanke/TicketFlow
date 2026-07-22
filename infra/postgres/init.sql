-- TicketFlow PostgreSQL Initialization
-- Creates all PostgreSQL databases for services that use PostgreSQL

CREATE DATABASE ticketflow_users;
CREATE DATABASE ticketflow_bookings;
CREATE DATABASE ticketflow_inventory;

-- Connect to users DB and create extensions
\connect ticketflow_users
CREATE EXTENSION IF NOT EXISTS "uuid-ossp";

-- Connect to bookings DB and create extensions
\connect ticketflow_bookings
CREATE EXTENSION IF NOT EXISTS "uuid-ossp";

-- Connect to inventory DB and create extensions
\connect ticketflow_inventory
CREATE EXTENSION IF NOT EXISTS "uuid-ossp";

CREATE DATABASE ticketflow_search;
CREATE DATABASE ticketflow_pricing;
CREATE DATABASE ticketflow_recommendations;

-- Connect to search DB and create extensions
\connect ticketflow_search
CREATE EXTENSION IF NOT EXISTS "uuid-ossp";

-- Connect to pricing DB and create extensions
\connect ticketflow_pricing
CREATE EXTENSION IF NOT EXISTS "uuid-ossp";

-- Connect to recommendations DB and create extensions
\connect ticketflow_recommendations
CREATE EXTENSION IF NOT EXISTS "uuid-ossp";
