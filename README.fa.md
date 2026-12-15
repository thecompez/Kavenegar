<div dir="rtl" lang="fa">

# کیت توسعهٔ کاوه‌نگار برای C++26

[English](README.md) | **فارسی**

این SDK همگام برای [REST API کاوه‌نگار](https://kavenegar.com/rest.html) با ماژول‌های بومی C++26 نوشته شده است. تنها وابستگی مستقیم خارجی آن libcurl برای HTTPS/TLS است؛ پردازش JSON و نگاشت داده‌ها با C++ و Reflection بومی انجام می‌شوند. هدرهای عمومی صرفاً ماژول‌های مالک اعلان‌ها را وارد می‌کنند و به کامپایلر و سامانهٔ ساخت پشتیبان ماژول نیاز دارند.

## پیش‌نیازها

- GCC 16.2 یا جدیدتر با قابلیت Reflection و گزینهٔ `-freflection`
- CMake 4.4 یا جدیدتر، Ninja و libcurl 7.85 یا جدیدتر
- استفاده از C++26 و فعال بودن اسکن وابستگی ماژول‌ها

پیکربندی تأییدشده Linux x86-64 با GCC 16.2.0، CMake 4.4.5، libstdc++ با ABI پیش‌فرض و libcurl اشتراکی 8.24.0 است. پشتیبانی از سایر کامپایلرها و سیستم‌عامل‌ها هنوز تأیید نشده است. این نسخه جایگزین بدون ماژول برای C++17/20/23 ارائه نمی‌کند.

## دریافت، ساخت و تست

</div>

```sh
git clone --branch main https://github.com/thecompez/Kavenegar.git
cd Kavenegar
cmake -S . -B out/debug -G Ninja -DCMAKE_CXX_COMPILER=g++-16 -DCMAKE_BUILD_TYPE=Debug
cmake --build out/debug --parallel
ctest --test-dir out/debug --output-on-failure --no-tests=error
```

<div dir="rtl" lang="fa">

نام اجرایی کامپایلر را با نصب خود تطبیق دهید. نمونهٔ آفلاین و تست‌ها به API Key یا ارتباط با سرویس نیاز ندارند.

## استفاده در پروژهٔ خودتان

در صورت قرار دادن سورس SDK در زیرپوشهٔ `Kavenegar`، از `add_subdirectory(Kavenegar)` و لینک به `Kavenegar::Sdk` استفاده کنید. برای استفاده از بستهٔ نصب‌شده، ابتدا آن را نصب کنید:

</div>

```sh
cmake --install out/debug --prefix "$PWD/out/install"
```

<div dir="rtl" lang="fa">

نمونهٔ فایل `CMakeLists.txt` پروژهٔ مصرف‌کننده:

</div>

```cmake
cmake_minimum_required(VERSION 4.4)
project(MyApp LANGUAGES CXX)
find_package(Kavenegar 2.0.0 EXACT CONFIG REQUIRED COMPONENTS Modules)
add_executable(my_app main.cpp)
set_target_properties(my_app PROPERTIES CXX_STANDARD 26
    CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
target_link_libraries(my_app PRIVATE Kavenegar::Sdk)
```

<div dir="rtl" lang="fa">

در زمان پیکربندی پروژهٔ مصرف‌کننده، مسیر نصب را با `-DCMAKE_PREFIX_PATH=/absolute/path/to/install` مشخص کنید. از همان نسخهٔ کامپایلر، معماری و ABI تولیدکننده استفاده کنید؛ بسته سورس رابط ماژول‌ها و فرادادهٔ CMake را نصب می‌کند، نه BMI قابل‌حمل بین کامپایلرها.

### اولین برنامه: دریافت اعتبار حساب

کلید API را با روشی امن در متغیر محیطی `KAVENEGAR_API_KEY` قرار دهید. کلید را در کد، مخزن یا گزارش‌ها ذخیره نکنید.

</div>

```cpp
#include <cstdlib>
#include <iostream>

import kavenegar;

auto main() -> int
{
    const auto* key = std::getenv("KAVENEGAR_API_KEY");
    if (!key || !*key) {
        return 1;
    }

    const kavenegar::sdk::Client client{key};
    const auto result = client.accountInfo();
    if (!result) {
        return 2;
    }

    const auto account = kavenegar::sdk::decodeAccount(*result);
    if (!account) {
        return 3;
    }

    std::cout << account->remainingCredit << '\n';
    return 0;
}
```

<div dir="rtl" lang="fa">

اعتبار حساب بر حسب ریال است. عملیات همگام است و تا پایان درخواست منتظر می‌ماند. برای مدیریت خطاها از نتیجهٔ `std::expected` استفاده کنید.

### استفاده از هدر به‌جای import

</div>

```cpp
#include <kavenegar/client.hpp>
```

```cmake
find_package(Kavenegar 2.0.0 EXACT CONFIG REQUIRED COMPONENTS Headers)
target_link_libraries(my_app PRIVATE Kavenegar::Headers)
```

<div dir="rtl" lang="fa">

تنظیمات C++26 و اسکن ماژول‌ها همچنان ضروری‌اند. `Kavenegar::Headers` و `Kavenegar::Sdk` به همان کتابخانه اشاره دارند. نام قبلی `import kavenegar.sdk;` نیز معتبر است.

## راهنمای عملیات

- [مثال‌های ارسال پیامک، رمز یک‌بارمصرف، ارسال گروهی، وضعیت و حساب](examples/README.fa.md)
- [مرجع کامل مسیرهای REST، داده‌ها و مدیریت خطا](docs/API.fa.md)
- [سازگاری، نصب و محدودیت‌های فنی](docs/COMPATIBILITY.fa.md)

## مستندات API

برای تولید HTML و XML اعلان‌های انگلیسی به Doxygen و Graphviz نیاز دارید:

</div>

```sh
cmake -S . -B out/debug -G Ninja -DCMAKE_CXX_COMPILER=g++-16 -DKAVENEGAR_BUILD_DOCS=ON
cmake --build out/debug --target kavenegar_docs
```

<div dir="rtl" lang="fa">

خروجی در `out/debug/docs/html/index.html` و `out/debug/docs/xml/index.xml` است. مستندات اعلان‌ها انگلیسی‌اند؛ راهنمای مصرف به هر دو زبان در دسترس است.

## معماری و مجوز

ماژول ورودی `kavenegar`، رابط اصلی `kavenegar.sdk` را بازصادر می‌کند. ماژول‌های JSON، مدل و انتقال مسئولیت‌های مستقل دارند؛ REST و Codec ماژول‌های خصوصی هستند. ارسال پیامک ممکن است هزینه داشته باشد؛ خطای مبهم شبکه را بدون بررسی وضعیت دوباره ارسال نکنید.

مجوز: [MIT](LICENSE). نسخهٔ 2.0.0 در پیکربندی ثبت‌شده تأیید شده و انتشار رسمی Release انجام نشده است. [مستندات مهندسی انگلیسی](docs/ENGINEERING.md).

</div>
