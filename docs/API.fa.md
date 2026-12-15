<div dir="rtl" lang="fa">

# مرجع عملیات REST کاوه‌نگار

[English](API.md) | **فارسی** | [راهنمای اصلی](../README.fa.md)

برای استفاده از API، ماژول `kavenegar` یا هدر `kavenegar/client.hpp` را مصرف کنید. نوع اصلی `kavenegar::sdk::Client` است. در جدول زیر نام واقعی متد و پارامترهای پروتکل بدون ترجمه باقی مانده‌اند تا بتوان آن‌ها را در کد استفاده کرد.

## مسیرهای سرویس

این SDK ۳۱ مسیر JSON غیر از بارگذاری و یک مسیر بارگذاری رسانه از [مستند REST اصلی](https://kavenegar.com/rest.html) را پوشش می‌دهد. API نمایندگان فروش و پاسخ XML در دامنهٔ این نسخه نیست. متدهای دارای `Parameters` نام/مقدارهای کدنشده دریافت می‌کنند و SDK رمزگذاری لازم را انجام می‌دهد. متدهای متداول ورودی نوع‌دار نیز دارند.

| مسیر REST | متد Client | قرارداد پارامتر |
|---|---|---|
| sms/send | `send` | receptor، message، SendOptions؛ GET یا POST (پیش‌فرض) |
| sms/sendarray | `sendArray` | آرایهٔ Sms و BatchOptions؛ آرایه‌های JSON با POST |
| sms/status | `status` | شناسه‌های مثبت پیام |
| sms/statuslocalmessageid | `statusByLocalId` | شناسه‌های محلی مثبت |
| sms/statusbyreceptor | `statusByReceptor` | receptor، startdate، enddate اختیاری |
| sms/select | `select` | شناسه‌های مثبت پیام |
| sms/selectoutbox | `selectOutbox` | startdate، enddate و sender اختیاری |
| sms/latestoutbox | `latestOutbox` | pagesize و sender اختیاری |
| sms/countoutbox | `countOutbox` | startdate، enddate و status اختیاری |
| sms/cancel | `cancel` | شناسه‌های مثبت پیام |
| sms/receive | `receive` | linenumber، isread |
| sms/inboxpaged | `inboxPaged` | linenumber، isread؛ startdate، enddate، pagenumber اختیاری |
| sms/countinbox | `countInbox` | startdate؛ enddate، linenumber، isread اختیاری |
| line/blocked/list | `blockedList` | linenumber؛ blockreason، startdate، pagenumber اختیاری |
| line/blocked/add | `blockedAdd` | linenumber، receptor؛ POST چندبخشی |
| line/blocked/remove | `blockedRemove` | linenumber، receptor؛ DELETE |
| line/blocked/exists | `blockedExists` | linenumber، receptor |
| verify/lookup | `verify` | receptor، token، template، VerifyOptions |
| verify/templatelist | `templateList` | page، apiKey، localId اختیاری |
| verify/clonetemplate | `cloneTemplate` | sourceTemplateId یا sourceTemplateName، newTemplateName؛ فیلدهای حساب فرعی اختیاری |
| verify/addtemplate | `addTemplate` | sourceType، sendMethod، name؛ سایر فیلدهای الگو طبق مرجع REST |
| verify/updatetemplate | `updateTemplate` | templateId، sourceType، sendMethod، name؛ سایر فیلدهای الگو طبق مرجع REST |
| verify/gettemplate | `getTemplate` | id، apiKey و localId اختیاری |
| verify/deletetemplate | `deleteTemplate` | id، apiKey و localId اختیاری |
| call/maketts | `makeTts` | receptor، message؛ date، localid، repeat، tag اختیاری |
| account/info | `accountInfo` | بدون پارامتر |
| account/config | `accountConfig` | apilogs، debugmode، defaultsender، mincreditalarm، resendfailed؛ GET برای خواندن و POST برای تغییر |
| media/upload | `uploadMedia` | Upload شامل نام فایل، نوع MIME و بایت‌های باینری مالکیتی |
| media/list | `mediaList` | page و size اختیاری |
| media/get | `mediaGet` | id |
| media/delete | `mediaDelete` | id؛ DELETE |
| utils/getdate | `getDate` | بدون پارامتر |

نمونهٔ دریافت صندوق ورودی صفحه‌بندی‌شده:

</div>

```cpp
const auto result = client.inboxPaged({
    {"linenumber", "YOUR_LINE"},
    {"isread", "0"},
    {"pagenumber", "1"}
});
```

<div dir="rtl" lang="fa">

## قرارداد پاسخ و خطا

`Result` معادل `std::expected<Response, Error>` است. موفقیت نیازمند HTTP 200 و JSON معتبر با ساختار `return`، status عدد صحیح 200 و message رشته‌ای است. کد موفق API تضمین تحویل پیام نیست.

| ErrorKind | معنا |
|---|---|
| InvalidInput | ورودی در اعتبارسنجی محلی رد شده است |
| Transport | تبادل HTTPS انجام نشده یا کامل نشده است |
| Http | وضعیت HTTP غیرموفق |
| Protocol | JSON، ساختار پاسخ یا دادهٔ موردانتظار نامعتبر |
| Api | سرویس درخواست را رد کرده است |

در پاسخ HTTP ناموفق، در صورت وجود status معتبر سرویس حفظ می‌شود. فیلدهای `entries` و `metadata` دارای مقادیر JSON تغییرناپذیر و مالکیتی هستند. متدهای `get`، `at`، `asString`، `asInteger`، `asNumber` و `asBoolean` نوع ناسازگار را به‌طور ضمنی تبدیل نمی‌کنند. مقدار فرزند حافظهٔ پشتیبان خود را حفظ می‌کند.

`decodeMessages` و `decodeAccount` مدل‌های متداول را با Reflection بومی اعتبارسنجی می‌کنند. برای شمارش‌ها، رسانه، الگوها و سایر پاسخ‌های تخصصی از دسترسی نوع‌دار JSON استفاده کنید. پاسخ خام برای تشخیص خطا نگهداری می‌شود و ممکن است دادهٔ خصوصی داشته باشد.

## انتقال و امنیت

انتقال پیش‌فرض اعتبار گواهی TLS و نام میزبان را بررسی می‌کند؛ Redirect و تلاش مجدد خودکار ندارد. مهلت اتصال ۵ ثانیه و مهلت کل ۳۰ ثانیه است؛ پاسخ و فرم کدشده به ۸ MiB محدود می‌شوند. در خطای مبهم ممکن است پیام قبلاً پذیرفته شده باشد؛ قبل از تلاش مجدد وضعیت یا شناسهٔ محلی را بررسی کنید.

کلید، OTP، متن پیام، URL و پاسخ خام را ثبت نکنید. انتقال تزریقی `TransportResult` شامل `HttpResponse` خام برمی‌گرداند؛ Codec تنها مسئول ساخت پاسخ معتبر SDK است. انتقال سفارشی همگام و هنگام اشتراک بین نخ‌ها باید thread-safe باشد. خطاهای تخصیص حافظه و استثناهای انتقال سفارشی به فراخواننده منتقل می‌شوند.

## اعتبارسنجی و محدودیت‌ها

SDK پارامترهای لازم، ناشناخته یا تکراری، اندازهٔ آرایه، UTF-8، شناسه‌ها، صفحه‌بندی، نوع/اندازه/پسوند رسانه و قرارداد پاسخ را بررسی می‌کند. سرویس مرجع نهایی مجوز حساب، قالب شماره، تأیید الگو، بازهٔ زمان و مدت ویدیو است.

به دلیل تعارض مستند REST دربارهٔ سقف شناسهٔ محلی (۵۰۰ در برابر ۳۰۰۰)، SDK سقف محافظه‌کارانهٔ ۵۰۰ را اعمال می‌کند. `localmessageids` در ارسال گروهی آرایهٔ JSON است. فیلدهای منبع در ساخت الگو به‌دلیل تعارض مثال و جدول مستند اصلی در اعتبارسنجی محلی اختیاری‌اند. این ابهام‌ها هنوز نیازمند تست واقعی سرویس هستند.

[مثال‌های اجرایی](../examples/README.fa.md) | [قرارداد سازگاری](COMPATIBILITY.fa.md)

</div>
