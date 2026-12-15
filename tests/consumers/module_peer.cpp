#include <kavenegar/client.hpp>

auto moduleRoundTrip(const kavenegar::sdk::Client& client) -> kavenegar::sdk::Result
{
    return client.accountInfo();
}
