// <auth> on Windows: Windows Hello, through the WinRT class UserConsentVerifier. Signing in is
// src/_auth/loopback.esk. combase.dll is loaded when it is needed, and the interfaces are
// declared here: not every MinGW-w64 has them.
#include <windows.h>
#include <objbase.h>
#include <stdlib.h>
#include <string.h>
#include "ui_native.h"

typedef struct Object Object;
// IUnknown (0 to 2), IInspectable (3 to 5) and what each interface adds.
struct Object { void **methods; };
#define CALL(type, object, at) ((type)(object)->methods[at])
typedef HRESULT (STDMETHODCALLTYPE *QueryFn)(Object *, REFIID, void **);
typedef ULONG (STDMETHODCALLTYPE *ReleaseFn)(Object *);
typedef HRESULT (STDMETHODCALLTYPE *CheckFn)(Object *, Object **);
typedef HRESULT (STDMETHODCALLTYPE *RequestFn)(Object *, HWND, void *, REFIID, void **);
typedef HRESULT (STDMETHODCALLTYPE *ReadIntFn)(Object *, int *);

static const GUID verifier_statics = {0xaf4f3f91, 0x564c, 0x4ddc, {0xb8, 0xb5, 0x97, 0x34, 0x47, 0x62, 0x7c, 0x65}};
static const GUID verifier_interop = {0x39e050c3, 0x4e74, 0x441a, {0x8d, 0xc0, 0xb8, 0x11, 0x04, 0xdf, 0x94, 0x9c}};
static const GUID result_operation = {0xfd596ffd, 0x2318, 0x558f, {0x9d, 0xbe, 0xd2, 0x1d, 0xf4, 0x37, 0x64, 0xa5}};
static const GUID async_info = {0x00000036, 0, 0, {0xc0, 0, 0, 0, 0, 0, 0, 0x46}};

static HRESULT (WINAPI *make_string)(const wchar_t *, UINT32, void **);
static HRESULT (WINAPI *drop_string)(void *);
static HRESULT (WINAPI *get_factory)(void *, REFIID, void **);
static HRESULT (WINAPI *ro_initialize)(int);

static int load(void) {
    static int state;
    if (!state) {
        HMODULE combase = LoadLibraryW(L"combase.dll");
        if (combase) {
            make_string = (HRESULT (WINAPI *)(const wchar_t *, UINT32, void **))(void *)GetProcAddress(combase, "WindowsCreateString");
            drop_string = (HRESULT (WINAPI *)(void *))(void *)GetProcAddress(combase, "WindowsDeleteString");
            get_factory = (HRESULT (WINAPI *)(void *, REFIID, void **))(void *)GetProcAddress(combase, "RoGetActivationFactory");
            ro_initialize = (HRESULT (WINAPI *)(int))(void *)GetProcAddress(combase, "RoInitialize");
        }
        state = make_string && drop_string && get_factory && ro_initialize ? 1 : -1;
    }
    return state > 0;
}

static void release(Object *object) { if (object) CALL(ReleaseFn, object, 2)(object); }

static Object *verifier(const GUID *interface_id) {
    static const wchar_t name[] = L"Windows.Security.Credentials.UI.UserConsentVerifier";
    void *text = NULL;
    Object *found = NULL;
    if (SUCCEEDED(make_string(name, (UINT32)wcslen(name), &text))) {
        if (FAILED(get_factory(text, interface_id, (void **)&found))) found = NULL;
        drop_string(text);
    }
    return found;
}

// Waits for an IAsyncOperation of an enumeration: its value, or -1. `ms` 0: as long as it takes.
static int await(Object *operation, DWORD ms) {
    Object *info = NULL;
    int status = 0, value = -1;
    if (FAILED(CALL(QueryFn, operation, 0)(operation, &async_info, (void **)&info))) return -1;
    DWORD start = GetTickCount();
    while (SUCCEEDED(CALL(ReadIntFn, info, 7)(info, &status)) && status == 0 && (!ms || GetTickCount() - start < ms)) Sleep(ms ? 5 : 50);
    // GetResults, after put_Completed and get_Completed.
    if (status == 1 && FAILED(CALL(ReadIntFn, operation, 8)(operation, &value))) value = -1;
    release(info);
    return value;
}

static DWORD WINAPI ask_kind(LPVOID out) {
    ro_initialize(1);
    Object *statics = verifier(&verifier_statics), *operation = NULL;
    if (statics && SUCCEEDED(CALL(CheckFn, statics, 6)(statics, &operation)) && operation) {
        // UserConsentVerifierAvailability_Available is 0.
        *(int *)out = await(operation, 2000) == 0 ? 3 : 0;
    }
    release(operation);
    release(statics);
    CoUninitialize();
    return 0;
}

int biometric_native_kind(void) {
    static int kind;
    static DWORD asked;
    // Blocks may ask at each render.
    if (asked && GetTickCount() - asked < 5000) return kind;
    if (!load()) return 0;
    int found = 0;
    HANDLE thread = CreateThread(NULL, 0, ask_kind, &found, 0, NULL);
    if (!thread) return 0;
    WaitForSingleObject(thread, INFINITE);
    CloseHandle(thread);
    kind = found;
    asked = GetTickCount() | 1;
    return kind;
}

typedef struct Check { HWND window; wchar_t *reason; } Check;

static DWORD WINAPI ask_check(LPVOID data) {
    Check *check = data;
    // UserConsentVerificationResult, in its order.
    static const char *const words[] = {"ok", "unavailable", "unavailable", "unavailable", "failed", "locked", "cancelled"};
    const char *word = "failed";
    ro_initialize(1);
    Object *interop = verifier(&verifier_interop), *operation = NULL;
    void *text = NULL;
    make_string(check->reason, (UINT32)wcslen(check->reason), &text);
    if (interop && SUCCEEDED(CALL(RequestFn, interop, 6)(interop, check->window, text, &result_operation, (void **)&operation)) && operation) {
        int result = await(operation, 0);
        if (result >= 0 && result < (int)(sizeof words / sizeof *words)) word = words[result];
    }
    drop_string(text);
    release(operation);
    release(interop);
    CoUninitialize();
    ui_native_emit("biometric", word);
    free(check->reason);
    free(check);
    return 0;
}

// Windows Hello always offers its PIN too.
void biometric_native_check(const char *reason, int allow_passcode) {
    (void)allow_passcode;
    if (!load()) { ui_native_emit("biometric", "unavailable"); return; }
    Check *check = calloc(1, sizeof *check);
    int n = MultiByteToWideChar(CP_UTF8, 0, reason, -1, NULL, 0);
    check->reason = calloc((size_t)n + 1, sizeof(wchar_t));
    MultiByteToWideChar(CP_UTF8, 0, reason, -1, check->reason, n);
    check->window = ui_native_window();
    HANDLE thread = CreateThread(NULL, 0, ask_check, check, 0, NULL);
    if (thread) CloseHandle(thread);
    else { free(check->reason); free(check); ui_native_emit("biometric", "failed"); }
}
