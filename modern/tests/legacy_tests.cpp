#include <Kavenegar>
#include <stdexcept>

int main()
{
    Kavenegar::KavenegarApi first{Kavenegar::Method::GET, "1000", "invalid/key"};
    Kavenegar::KavenegarApi second{Kavenegar::Method::POST, "", "other/key"};
    if (first.apiKey() != "invalid/key" || second.getResult() != "Unknown") {
        return 1;
    }
    try {
        first.send("09120000000", "test");
        return 2;
    } catch (const std::runtime_error&) {
        if (!first.getResult().empty() || second.getResult() != "Unknown") {
            return 3;
        }
    }
    return 0;
}
