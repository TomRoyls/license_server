#pragma once

#include <memory>

#include <crow.h>

#include "api/handlers/AppHandler.hpp"
#include "api/handlers/GroupHandler.hpp"
#include "api/handlers/LicenseCheckHandler.hpp"
#include "api/handlers/LicenseHandler.hpp"
#include "api/handlers/OAuthHandler.hpp"
#include "api/middleware/AuthMiddleware.hpp"
#include "config/Config.hpp"

namespace license_server {

using CrowApp = crow::App<AuthMiddleware>;

void register_routes(CrowApp& app,
                     OAuthHandler& oauth_handler,
                     AppHandler& app_handler,
                     LicenseHandler& license_handler,
                     GroupHandler& group_handler,
                     LicenseCheckHandler& check_handler,
                     const Config& cfg);

}
