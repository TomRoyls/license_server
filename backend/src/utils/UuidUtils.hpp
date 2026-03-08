#pragma once
#include <cstddef>
#include <string>

namespace license_server {

std::string generate_uuid();
std::string generate_session_id();
std::string generate_secure_random(size_t bytes);
std::string base64url_encode(const std::string& input);
std::string base64url_encode(const unsigned char* data, size_t len);

}
