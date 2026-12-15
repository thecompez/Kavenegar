#include <concepts>

import kavenegar.model;
import kavenegar.transport;

using ModelResponse = kavenegar::model::Response;

import kavenegar.sdk;
import kavenegar;

static_assert(std::same_as<ModelResponse, kavenegar::sdk::Response>);

int main()
{
    const kavenegar::sdk::Client client{""};
    const auto result = client.accountInfo();
    return !result && result.error().kind == kavenegar::sdk::ErrorKind::InvalidInput ? 0 : 1;
}
