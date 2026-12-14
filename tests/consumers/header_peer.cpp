#include <kavenegar/client.hpp>

auto headerRoundTrip(const kavenegar::sdk::Client& client) -> kavenegar::sdk::Result
{
    return client.accountInfo();
}
