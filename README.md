# License Server

A self-hosted software license management server with OAuth/OpenID Connect authentication.

## Features

- **OAuth 2.0 / OpenID Connect Authentication** - Integrates with any OIDC-compliant identity provider
- **JWT Token Verification** - Supports JWKS, PEM files, or shared secrets
- **License Management** - Issue, track, and revoke software licenses
- **Group-Based Access Control** - Admin permissions via OIDC group claims
- **Multi-Database Support** - SQLite for development, MariaDB for production
- **Modern Frontend** - Svelte 5 with TypeScript

## Tech Stack

| Component | Technology |
|-----------|------------|
| Backend | C++23, Crow (REST framework) |
| Frontend | Svelte 5, TypeScript, Vite |
| Databases | SQLite, MariaDB |
| Auth | OAuth 2.0, OpenID Connect, JWT |

## Quick Start

### Using Docker (Recommended)

1. Copy the example environment and configure:
   ```bash
   cp config.yml.example config.yml
   # Edit config.yml with your OAuth provider details
   ```

2. Create a `.env` file with your secrets:
   ```env
   DB_PASSWORD=your-secure-password
   DB_ROOT_PASSWORD=your-root-password
   OAUTH_DISCOVERY_URL=https://your-idp.example.com/.well-known/openid-configuration
   OAUTH_CLIENT_ID=license-server
   OAUTH_CLIENT_SECRET=your-client-secret
   OAUTH_REDIRECT_URI=https://your-domain.example.com/api/v1/auth/callback
   JWT_JWKS_URL=https://your-idp.example.com/.well-known/jwks.json
   JWT_ISSUER=https://your-idp.example.com
   JWT_AUDIENCE=license-server
   ```

3. Start the services:
   ```bash
   docker-compose up -d
   ```

The application will be available at `http://localhost:8080`.

### Manual Build

#### Prerequisites

- C++23 compiler (GCC 13+ or Clang 16+)
- CMake 3.25+
- OpenSSL
- libcurl
- SQLite3
- MariaDB client libraries
- Node.js 18+ (for frontend)

#### Build Backend

```bash
cd backend
mkdir build && cd build
cmake ..
make -j$(nproc)
```

#### Build Frontend

```bash
cd frontend
npm install
npm run build
```

#### Run

```bash
./backend/build/license_server --config config.yml
```

## Configuration

Configuration is loaded from a YAML file. See `config.yml.example` for all available options.

Key configuration sections:

- **server** - Host, port, static file directory
- **database** - SQLite or MariaDB connection settings
- **oauth** - OAuth/OIDC provider configuration
- **jwt** - JWT verification settings (JWKS, PEM, or secret)
- **free_quota** - Monthly license quota settings

Environment variables can override config file settings using the `LS_` prefix (e.g., `LS_DB_HOST` maps to `database.db_host`).

## API

The server exposes a REST API under `/api/v1/`:

- `GET /api/v1/auth/login` - Initiate OAuth login
- `GET /api/v1/auth/callback` - OAuth callback endpoint
- `GET /api/v1/auth/logout` - Logout and clear session
- `GET /api/v1/auth/me` - Get the current authenticated user
- `GET /api/v1/apps` - List applications
- `GET /api/v1/licenses` - List licenses
- `GET /api/v1/groups` - List groups
- `POST /api/v1/groups/<id>/licenses` - Assign a license to a group
- `GET /api/v1/check?app=<slug>` - License check for an app. Note: for `free_quota` licenses each granted check consumes one unit of the user's quota — do not poll this endpoint for free-quota-licensed apps.
- `POST /api/v1/tokens/consume` - Consume tokens (body: `license_id`, `amount` (positive integer), `reason`). Returns 409 when the balance is insufficient.
- `POST /api/v1/floating/checkout` - Check out a floating seat (body: `license_id`, `ttl_seconds` (1-604800)). Returns 409 when all seats are taken.
- `POST /api/v1/floating/checkin` - Check in a floating seat (body: `license_id`)

API endpoints require authentication via session cookie or Bearer token.

## Project Structure

```
.
├── backend/
│   ├── src/
│   │   ├── api/           # REST API handlers and routing
│   │   ├── auth/          # OAuth, JWT, session management
│   │   ├── config/        # Configuration loading
│   │   ├── database/      # Database abstraction
│   │   ├── models/        # Data models
│   │   ├── services/      # Business logic
│   │   └── utils/         # Utilities
│   └── CMakeLists.txt
├── frontend/
│   ├── src/
│   │   ├── components/    # Svelte components
│   │   ├── pages/         # Page components
│   │   ├── lib/           # Utilities
│   │   └── routes/        # Route definitions
│   └── package.json
├── tests/
│   ├── docker/            # Docker-based integration tests
│   └── playwright/        # E2E tests
├── docker-compose.yml
├── Dockerfile
└── config.yml.example
```

## Development

### Backend Development

```bash
cd backend
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Debug ..
make -j$(nproc)
```

### Frontend Development

```bash
cd frontend
npm install
npm run dev
```

The frontend dev server proxies API requests to `http://localhost:8080`.

## Testing

### Full E2E Stack (Docker)

```bash
docker compose -f tests/docker/docker-compose.test.yml up -d --build
cd tests/playwright
npm install
npx playwright install chromium
npx playwright test
```

### E2E Tests

```bash
cd tests/playwright
npm install
npx playwright test
```

## Security Considerations

- Always use HTTPS in production
- Configure proper CORS settings
- Use strong, unique secrets for OAuth client and JWT signing
- Regularly rotate JWT signing keys
- Set appropriate cookie flags (Secure, HttpOnly, SameSite)
- Run behind TLS; the session cookie is marked Secure and will not be sent over plain HTTP (browsers exempt http://localhost)

## License

This project is licensed under the GNU Affero General Public License v3.0 (AGPL-3.0). See the [LICENSE](LICENSE) file for details.

This means:
- You can use, modify, and distribute this software
- If you modify and run it as a network service, you must provide the source code to users
- Derivative works must also be licensed under AGPL-3.0
