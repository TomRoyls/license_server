#include <csignal>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <atomic>
#include <chrono>

#include <crow.h>

#include "api/Router.hpp"
#include "api/handlers/AppHandler.hpp"
#include "api/handlers/GroupHandler.hpp"
#include "api/handlers/LicenseCheckHandler.hpp"
#include "api/handlers/LicenseHandler.hpp"
#include "api/handlers/OAuthHandler.hpp"
#include "api/middleware/AuthMiddleware.hpp"
#include "auth/JwksManager.hpp"
#include "auth/JwtVerifier.hpp"
#include "auth/OAuthManager.hpp"
#include "config/Config.hpp"
#include "database/Database.hpp"
#include "services/AppService.hpp"
#include "services/GroupService.hpp"
#include "services/LicenseService.hpp"
#include "services/UserService.hpp"
#include "session/SessionManager.hpp"

namespace fs = std::filesystem;
using namespace license_server;

// Background expiry loop — runs every 60 seconds to clean up stale floating checkouts
static std::atomic<bool> g_running{true};

static void expiry_loop(LicenseService& licenses) {
    while (g_running.load(std::memory_order_relaxed)) {
        for (int i = 0; i < 60 && g_running.load(std::memory_order_relaxed); ++i) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
        if (g_running.load(std::memory_order_relaxed)) {
            try {
                licenses.expire_floating_checkouts();
            } catch (const std::exception& e) {
                std::cerr << "[expiry] " << e.what() << "\n";
            }
        }
    }
}

static void print_usage(const char* argv0) {
    std::cerr << "Usage: " << argv0 << " [config_file]\n"
              << "  config_file  Path to YAML config file (default: config.yml)\n"
              << "\nAll config options can also be set via environment variables.\n"
              << "See config.yml.example for available options.\n";
}

int main(int argc, char* argv[]) {
    // ── Config ────────────────────────────────────────────────────────────────
    std::string config_path;
    if (argc == 2) {
        std::string arg1 = argv[1];
        if (arg1 == "--help" || arg1 == "-h") {
            print_usage(argv[0]);
            return 0;
        }
        config_path = arg1;
    } else if (argc > 2) {
        print_usage(argv[0]);
        return 1;
    }

    Config cfg;
    try {
        cfg = Config::load(config_path);
    } catch (const std::exception& e) {
        std::cerr << "[config] Failed to load config: " << e.what() << "\n";
        return 1;
    }

    // ── Database ──────────────────────────────────────────────────────────────
    std::unique_ptr<Database> db;
    try {
        db = std::make_unique<Database>(cfg.database);
        db->run_migrations();
        std::cout << "[db] Migrations applied successfully\n";
    } catch (const std::exception& e) {
        std::cerr << "[db] Failed to initialize database: " << e.what() << "\n";
        return 1;
    }

    // ── Auth ──────────────────────────────────────────────────────────────────
    std::shared_ptr<JwksManager> jwks;
    try {
        jwks = std::make_shared<JwksManager>(cfg.jwt);
    } catch (const std::exception& e) {
        std::cerr << "[auth] Failed to create JWKS manager: " << e.what() << "\n";
        return 1;
    }

    JwtVerifier verifier(cfg.jwt, cfg.oauth.groups_claim, jwks);

    OAuthManager oauth(cfg.oauth);

    // ── Services ──────────────────────────────────────────────────────────────
    SessionManager sessions(*db);
    UserService    users(*db);
    AppService     apps(*db);
    GroupService   groups(*db);
    LicenseService licenses(*db, cfg.free_quota);

    // ── Background expiry thread ───────────────────────────────────────────────
    std::thread expiry_thread(expiry_loop, std::ref(licenses));

    // ── Handlers ──────────────────────────────────────────────────────────────
    OAuthHandler       oauth_handler(oauth, verifier, sessions, users, cfg.oauth);
    AppHandler         app_handler(apps);
    LicenseHandler     lic_handler(licenses);
    GroupHandler       grp_handler(groups, licenses, cfg.oauth);
    LicenseCheckHandler chk_handler(apps, groups, licenses);

    // ── Crow app + middleware ─────────────────────────────────────────────────
    AuthMiddleware auth_mw(sessions, verifier, users, cfg.oauth);
    CrowApp crow_app(auth_mw);

    // Crow logging: disable noisy request logs in production, keep errors
    if (!cfg.server.debug) {
        crow::logger::setLogLevel(crow::LogLevel::Warning);
    }

    // ── Static file serving ────────────────────────────────────────────────────
    // Serve frontend SPA and assets from static_dir
    const std::string& static_dir = cfg.server.static_dir;
    if (fs::exists(static_dir) && fs::is_directory(static_dir)) {
        // Serve /assets/* static files
        CROW_ROUTE(crow_app, "/assets/<path>")
        ([&static_dir](const crow::request&, crow::response& res, std::string path) {
            auto file_path = fs::path(static_dir) / "assets" / path;
            // Resolve symlinks and ensure we stay within static_dir
            std::error_code ec;
            auto canonical = fs::canonical(file_path, ec);
            auto base      = fs::canonical(fs::path(static_dir), ec);
            if (ec || canonical.string().find(base.string()) != 0) {
                res.code = 403;
                res.end();
                return;
            }
            if (!fs::is_regular_file(canonical)) {
                res.code = 404;
                res.end();
                return;
            }
            res.set_static_file_info_unsafe(canonical.string());
            res.end();
        });

        // Serve favicon
        CROW_ROUTE(crow_app, "/favicon.ico")
        ([&static_dir](const crow::request&, crow::response& res) {
            auto file_path = fs::path(static_dir) / "favicon.ico";
            if (fs::is_regular_file(file_path)) {
                res.set_static_file_info_unsafe(file_path.string());
            } else {
                res.code = 404;
            }
            res.end();
        });

        // All remaining non-API routes: serve SPA index.html
        // (registered last so API routes take precedence)
        CROW_ROUTE(crow_app, "/<path>")
        ([&static_dir](const crow::request& req, crow::response& res, std::string path) {
            // Don't hijack API routes
            if (path.find("api/") == 0 || path.find("auth/") == 0) {
                res.code = 404;
                res.end();
                return;
            }
            (void)path;
            (void)req;
            auto index = fs::path(static_dir) / "index.html";
            if (fs::is_regular_file(index)) {
                res.set_static_file_info_unsafe(index.string());
            } else {
                res.code = 404;
                res.body = "Frontend not built";
            }
            res.end();
        });

        CROW_ROUTE(crow_app, "/")
        ([&static_dir](const crow::request&, crow::response& res) {
            auto index = fs::path(static_dir) / "index.html";
            if (fs::is_regular_file(index)) {
                res.set_static_file_info_unsafe(index.string());
            } else {
                res.code = 200;
                res.body = "License Server is running";
            }
            res.end();
        });

        std::cout << "[static] Serving frontend from " << static_dir << "\n";
    } else {
        std::cout << "[static] No static directory found at " << static_dir
                  << " — frontend will not be served\n";

        CROW_ROUTE(crow_app, "/")
        ([]() {
            return crow::response(200, "License Server is running (no frontend built)");
        });
    }

    // ── API Routes ────────────────────────────────────────────────────────────
    register_routes(crow_app, oauth_handler, app_handler, lic_handler,
                    grp_handler, chk_handler, cfg);

    // ── Signal handling (graceful shutdown) ───────────────────────────────────
    std::signal(SIGINT,  [](int) { g_running.store(false, std::memory_order_relaxed); });
    std::signal(SIGTERM, [](int) { g_running.store(false, std::memory_order_relaxed); });

    // ── Start server ──────────────────────────────────────────────────────────
    std::cout << "[server] Starting license_server on "
              << cfg.server.host << ":" << cfg.server.port
              << (cfg.server.debug ? " [DEBUG]" : "")
              << "\n";

    crow_app
        .bindaddr(cfg.server.host)
        .port(cfg.server.port)
        .multithreaded()
        .run();

    // ── Shutdown ──────────────────────────────────────────────────────────────
    g_running.store(false, std::memory_order_relaxed);
    if (expiry_thread.joinable()) {
        expiry_thread.join();
    }

    std::cout << "[server] Shutdown complete\n";
    return 0;
}
