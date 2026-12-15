<div dir="rtl" lang="fa">

# مثال‌های استفاده

[English](README.md) | **فارسی** | [راهنمای اصلی](../README.fa.md)

## اجرای آفلاین

این نمونه از انتقال تزریقی آزمایشی استفاده می‌کند و هیچ پیام واقعی ارسال نمی‌کند.

</div>

```sh
cmake -S . -B out/demo -G Ninja -DCMAKE_CXX_COMPILER=g++-16 -DKAVENEGAR_BUILD_EXAMPLES=ON
cmake --build out/demo
./out/demo/examples/kavenegar_offline
```

<div dir="rtl" lang="fa">

فایل [offline.cpp](offline.cpp) نمونهٔ کامل و تست‌شدهٔ ارسال، OTP، ارسال گروهی، وضعیت، تبدیل پاسخ به مدل و مدیریت خطا است.

## اجرای واقعی

فایل [live.cpp](live.cpp) سه فرمان `account`، `send` و `verify` دارد. کلید را به‌صورت امن از طریق محیط اجرای فرایند فراهم کنید. برای خواندن اعتبار حساب:

</div>

```sh
./out/demo/examples/kavenegar_live account
```

<div dir="rtl" lang="fa">

### ارسال پیامک

متغیرهای محیطی `KAVENEGAR_RECEPTOR` (شمارهٔ مجاز گیرنده)، `KAVENEGAR_MESSAGE` (متن) و در صورت نیاز `KAVENEGAR_SENDER` (خط فرستنده) را تنظیم کنید. فقط زمانی که عمداً می‌خواهید درخواست هزینه‌دار اجرا شود، `KAVENEGAR_CONFIRM_SEND=YES` را تنظیم کنید.

</div>

```sh
./out/demo/examples/kavenegar_live send
```

<div dir="rtl" lang="fa">

الگوی فراخوانی C++، پس از ساخت Client با کلید معتبر:

</div>

```cpp
kavenegar::sdk::SendOptions options{};
options.sender = "YOUR_SENDER";
options.localId = "101";

const auto result = client.send("YOUR_RECEPTOR", "سلام", options);
if (result) {
    const auto messages = kavenegar::sdk::decodeMessages(*result);
    // Check messages before reading their contents.
}
```

<div dir="rtl" lang="fa">

### ارسال رمز یک‌بارمصرف (OTP)

در پنل سرویس، الگوی تأییدشده داشته باشید. متغیرهای `KAVENEGAR_RECEPTOR`، `KAVENEGAR_TOKEN` و `KAVENEGAR_TEMPLATE` را تنظیم کنید و همان تأیید صریح ارسال را انجام دهید.

</div>

```sh
./out/demo/examples/kavenegar_live verify
```

```cpp
kavenegar::sdk::VerifyOptions options{};
options.type = "sms";
const auto result = client.verify("YOUR_RECEPTOR", "123456", "login", options);
```

<div dir="rtl" lang="fa">

### ارسال گروهی و استعلام وضعیت

در فایل آفلاین، آرایه‌ای از `Sms` شامل گیرنده، فرستنده و متن ساخته می‌شود. در صورت تعیین شناسه‌های محلی، تعداد آن‌ها باید با تعداد پیام‌ها برابر باشد. شناسهٔ سرویس با شناسهٔ محلی یکسان نیست.

</div>

```cpp
// Requires <array> and a constructed client.
const std::array batch{
    kavenegar::sdk::Sms{"YOUR_RECEPTOR_1", "YOUR_SENDER", "First"},
    kavenegar::sdk::Sms{"YOUR_RECEPTOR_2", "YOUR_SENDER", "Second"}};
kavenegar::sdk::BatchOptions options{};
options.localMessageIds = {201, 202};
const auto result = client.sendArray(batch, options);
```

```cpp
// Requires <array>, <cstdint> and actual positive service IDs.
const std::array<std::int64_t, 1> ids{42};
const auto result = client.status(ids);
```

<div dir="rtl" lang="fa">

شناسهٔ 42 صرفاً نمونه است؛ شناسهٔ واقعی پیام را از پاسخ ارسال دریافت کنید.

## مدیریت خطا

هر فراخوانی REST یک `Result` برمی‌گرداند. پیش از دسترسی به پاسخ، موفقیت را بررسی کنید. دستهٔ خطا از طریق `result.error().kind` مشخص می‌شود. موفقیت API به معنای تحویل پیام به گیرنده نیست.

## ساخت نمونه‌ها علیه بستهٔ نصب‌شده

</div>

```sh
cmake --install out/demo --prefix "$PWD/out/install"
cmake -S examples -B out/example-consumer -G Ninja \
    -DCMAKE_CXX_COMPILER=g++-16 -DCMAKE_PREFIX_PATH="$PWD/out/install"
cmake --build out/example-consumer
ctest --test-dir out/example-consumer --output-on-failure
```

<div dir="rtl" lang="fa">

CI نمونه‌های آفلاین را اجرا می‌کند و نمونهٔ واقعی را فقط می‌سازد. هیچ ارسال واقعی در تست‌ها انجام نمی‌شود. کلید، OTP، متن پیام، URL و پاسخ خام را در گزارش‌ها ننویسید. برای سایر عملیات به [مرجع API](../docs/API.fa.md) مراجعه کنید.

</div>
