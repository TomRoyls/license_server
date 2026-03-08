---
active: true
iteration: 2
max_iterations: 100
completion_promise: "DONE"
started_at: "2026-03-07T21:59:23.378Z"
session_id: "ses_335b00c96ffeYLzgHm2UYY2n2O"
strategy: "continue"
message_count_at_start: 1
---
Your task is to create a simple remote license server.
- Authentication in the webui is only possible through an oauth flow.
- API license checks will use an REST API and an JWT token for authentication
- There are 4 kind of license objects supported
  - Subscription Plans (have an start & end date (& duration) and optional an renew date)
  - Perpetual Licenses (basically an subscription with no end&renew date)
  - Addons (might be subscription or perpetual)
  - Tokens (basically consumables)
  - Free Quotas (like tokens, but only avaiable when user has nothing else, and might be reset every month/year, based on config)
- User Groups/Organisations should be synced from the jwt
- an group admin might assign tokens and floating subscriptions for the group
- license objects might be linked with one ore more apps, so that if the app checks for licenses only relevant objects need to be returned.

## Backend
The backend should be in C++ 23 using CMake as build system.
Use fetch_content to include Crow as rest lib and jwt-cpp as a jwt parser and rapidyaml as a yml library and sqlpp23 for sql.
Use the systems libcurl for http/https requests.
The backend will be run behind an reverse proxy, so http only is acceptable.

### Specifics
- Backend config can be done through env variable or config.yml
- Oauth server can be configured.
- JWT key source can be configured
- The backend should support sqlite and mysql/mariadb

## Frontend
For the frontend, use Svelte and https://oat.ink/ as the ui library. Serve all css/js yourself, do not use a CDN.
The frontend is a simple admin pannel to manager everything.


# General rules
- use git and regularly commit your work
- Plans extensively ahead
- Design everything in an expandable way, with good abstraction, OOP, and component reuse in mind
- Do not leave any stubs, everything needs a proper implementation
- Test extensively, setup an test environment you for validation using docker. You have playwright installed and configured, you are expected to use it to validate that everything is working fine in the admin pannel.
- If things are unclear ask for clerification early
