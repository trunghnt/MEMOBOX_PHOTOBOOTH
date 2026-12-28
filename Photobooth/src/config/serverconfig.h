#ifndef SERVERCONFIG_H
#define SERVERCONFIG_H

namespace ServerConfig {

inline constexpr const char *kBaseUrl = "https://next.nhgorganization.com/server/photobooth";
inline constexpr const char *kBoothId = "e853fa88-6ea0-4d97-ba6a-08df56920963";
inline constexpr const char *kBoothSecretBase64 = "fPkNDIhHqIXTfTYgjbeJjyAWJR8Oizhtr89rEzpVpZs=";

inline constexpr int kTransferTimeoutMs = 30000;

}

#endif // SERVERCONFIG_H
