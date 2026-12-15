# REST API contracts

**English** | [فارسی](API.fa.md)

All public operations use one native module-owned implementation through
`import kavenegar;` (or the existing `import kavenegar.sdk;`). The optional `#include <kavenegar/client.hpp>` wrapper works without a separate
import on the qualified GCC/CMake toolchain, with module scanning enabled.
See [consumer compatibility](COMPATIBILITY.md).

## Endpoint map

All 31 non-upload JSON routes and the multipart media upload documented in the main
[Kavenegar REST reference](https://kavenegar.com/rest.html) are represented. The separate
reseller API and XML responses are outside this SDK. Use the exact documented parameter names
in `Parameters` (unencoded name/value pairs); the SDK handles encoding. Named methods with
`Parameters` and `invoke(Endpoint, Parameters)` use one canonical route table. Send, OTP,
message-ID operations, batch sends and media upload have additional typed entry points.

| REST scope | Client method | Parameter contract |
|---|---|---|
| sms/send | `send` | receptor, message, `SendOptions`, GET or POST (default) |
| sms/sendarray | `sendArray` | span of `Sms`, `BatchOptions`; JSON arrays via POST |
| sms/status | `status` | span of positive message IDs |
| sms/statuslocalmessageid | `statusByLocalId` | span of positive local IDs |
| sms/statusbyreceptor | `statusByReceptor` | receptor, startdate, optional enddate |
| sms/select | `select` | span of positive message IDs |
| sms/selectoutbox | `selectOutbox` | startdate, optional enddate, sender |
| sms/latestoutbox | `latestOutbox` | optional pagesize, sender |
| sms/countoutbox | `countOutbox` | startdate, optional enddate, status |
| sms/cancel | `cancel` | span of positive message IDs |
| sms/receive | `receive` | linenumber, isread |
| sms/inboxpaged | `inboxPaged` | linenumber, isread, optional startdate, enddate, pagenumber |
| sms/countinbox | `countInbox` | startdate, optional enddate, linenumber, isread |
| line/blocked/list | `blockedList` | linenumber, optional blockreason, startdate, pagenumber |
| line/blocked/add | `blockedAdd` | linenumber, receptor; multipart POST |
| line/blocked/remove | `blockedRemove` | linenumber, receptor; DELETE |
| line/blocked/exists | `blockedExists` | linenumber, receptor |
| verify/lookup | `verify` | receptor, token, template, `VerifyOptions` |
| verify/templatelist | `templateList` | optional page, apiKey, localId |
| verify/clonetemplate | `cloneTemplate` | sourceTemplateId or sourceTemplateName, newTemplateName; optional subaccount fields |
| verify/addtemplate | `addTemplate` | sourceType, sendMethod, name; template fields per REST reference |
| verify/updatetemplate | `updateTemplate` | templateId, sourceType, sendMethod, name; template fields per REST reference |
| verify/gettemplate | `getTemplate` | id, optional apiKey, localId |
| verify/deletetemplate | `deleteTemplate` | id, optional apiKey, localId |
| call/maketts | `makeTts` | receptor, message, optional date, localid, repeat, tag |
| account/info | `accountInfo` | none |
| account/config | `accountConfig` | apilogs, debugmode, defaultsender, mincreditalarm, resendfailed; GET for read, POST for updates |
| media/upload | `uploadMedia` | `Upload` with filename, MIME and owned binary bytes |
| media/list | `mediaList` | optional page, size |
| media/get | `mediaGet` | id |
| media/delete | `mediaDelete` | id; DELETE |
| utils/getdate | `getDate` | none |

Example: `client.inboxPaged({{"linenumber", "YOUR_LINE"}, {"isread", "0"}, {"pagenumber", "1"}})`.

## Response and safety contract

`Result` is `std::expected<Response, Error>`. A success requires HTTP 200 and a valid JSON
`return` envelope with integer status 200 and a string message. Errors distinguish invalid
input, transport failure, HTTP failure, malformed JSON/envelope, and API rejection. Non-200
HTTP responses preserve a valid API status where available. `Response::entries` and `metadata`
provide immutable, owning typed JSON values; `get`, `at`, `asString`, `asInteger`, `asNumber`
and `asBoolean` never silently coerce incompatible types. Child values retain their backing
storage. `decodeMessages` and `decodeAccount` validate common DTOs through native C++26 reflection; specialized response
objects (media, templates, counts, blocked lists, pagination) use typed JSON accessors, not
individual DTOs. Raw bodies are retained for diagnostics and can contain private data.

Injected transports now return `TransportResult` containing a raw `HttpResponse`; only the reflection codec constructs a validated SDK `Response`. This is an intentional breaking change to custom transport implementations.

The default transport enforces TLS certificate/host verification, disallows redirects and
verbose logging, uses 5-second connect and 30-second total timeouts, bounds response bodies
and encoded forms to 8 MiB, and never automatically retries. An ambiguous timeout may mean
an SMS has already been accepted; use local IDs where supported. GET URLs contain the key
and potentially private parameters, so never log requests, URLs, raw bodies or error messages.
The default transport uses independent handles; injected transports must be synchronous and
thread-safe if the client is shared. Allocation failures or exceptions thrown by user-supplied
transports are not converted into expected errors.

The SDK checks required/unknown/duplicate parameters, array sizes, UTF-8, common ID limits,
pagination values, multipart media type/size/extension, and response schemas described above.
The service remains authoritative for account permissions, phone-number formats, template
approval/content, timestamp ranges, video duration, and service-specific restrictions.
The REST text conflicts on the local-ID limit (500 vs 3,000); the client uses the conservative
500. The group `localmessageids` field follows the documented JSON-array type. Template
creation's source fields are optional locally because the official example omits them despite
the table marking them mandatory. These ambiguities require live contract verification.

