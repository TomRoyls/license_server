#include "UuidUtils.hpp"

#include <openssl/rand.h>
#include <openssl/evp.h>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace license_server {

std::string generate_secure_random(size_t bytes) {
    std::vector<unsigned char> buf(bytes);
    if (RAND_bytes(buf.data(), static_cast<int>(bytes)) != 1)
        throw std::runtime_error("RAND_bytes failed");
    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (auto b : buf) oss << std::setw(2) << static_cast<int>(b);
    return oss.str();
}

std::string generate_uuid() {
    std::vector<unsigned char> buf(16);
    if (RAND_bytes(buf.data(), 16) != 1)
        throw std::runtime_error("RAND_bytes failed");

    buf[6] = (buf[6] & 0x0f) | 0x40;
    buf[8] = (buf[8] & 0x3f) | 0x80;

    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (int i = 0; i < 16; ++i) {
        if (i == 4 || i == 6 || i == 8 || i == 10) oss << '-';
        oss << std::setw(2) << static_cast<int>(buf[i]);
    }
    return oss.str();
}

std::string generate_session_id() {
    return generate_secure_random(32);
}

std::string base64url_encode(const unsigned char* data, size_t len) {
    static const char* b64url = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    std::string result;
    result.reserve(((len + 2) / 3) * 4);
    for (size_t i = 0; i < len; i += 3) {
        unsigned int b = data[i] << 16;
        if (i + 1 < len) b |= data[i+1] << 8;
        if (i + 2 < len) b |= data[i+2];
        result += b64url[(b >> 18) & 0x3f];
        result += b64url[(b >> 12) & 0x3f];
        if (i + 1 < len) result += b64url[(b >> 6) & 0x3f];
        if (i + 2 < len) result += b64url[b & 0x3f];
    }
    return result;
}

std::string base64url_encode(const std::string& input) {
    return base64url_encode(
        reinterpret_cast<const unsigned char*>(input.data()), input.size());
}

}
