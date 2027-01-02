/* Where the session tokens are kept on Windows (Credential Manager) and macOS (Keychain), one entry for each
 * account. On Linux `keyring.blood` asks libsecret instead. Nothing is ever written to a file or printed. */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#if defined(_WIN32)

#include <windows.h>
#include <wincred.h>

static void target(int64_t account, char out[64]) { snprintf(out, 64, "Bloodycord session %lld", (long long)account); }

int32_t bloodycord_secret_save(int64_t account, const uint8_t *in, size_t len) {
    char name[64];
    target(account, name);
    char user[] = "Discord";
    CREDENTIALA entry = {0};
    entry.Type = CRED_TYPE_GENERIC;
    entry.TargetName = name;
    entry.UserName = user;
    entry.Persist = CRED_PERSIST_LOCAL_MACHINE;
    entry.CredentialBlob = (LPBYTE)in;
    entry.CredentialBlobSize = (DWORD)len;
    return len <= CRED_MAX_CREDENTIAL_BLOB_SIZE && CredWriteA(&entry, 0) ? 0 : -1;
}

/* The length, 0 when there is none, or -1. */
int32_t bloodycord_secret_load(int64_t account, uint8_t *out, size_t cap) {
    char name[64];
    target(account, name);
    PCREDENTIALA entry = NULL;
    if (!CredReadA(name, CRED_TYPE_GENERIC, 0, &entry)) return GetLastError() == ERROR_NOT_FOUND ? 0 : -1;
    int32_t len = entry->CredentialBlobSize <= cap ? (int32_t)entry->CredentialBlobSize : -1;
    if (len > 0) memcpy(out, entry->CredentialBlob, (size_t)len);
    SecureZeroMemory(entry->CredentialBlob, entry->CredentialBlobSize);
    CredFree(entry);
    return len;
}

int32_t bloodycord_secret_clear(int64_t account) {
    char name[64];
    target(account, name);
    return CredDeleteA(name, CRED_TYPE_GENERIC, 0) || GetLastError() == ERROR_NOT_FOUND ? 0 : -1;
}

#elif defined(__APPLE__)

#include <CoreFoundation/CoreFoundation.h>
#include <Security/Security.h>

/* What finds an account's entry. */
static CFMutableDictionaryRef entry(int64_t account) {
    char text[32];
    snprintf(text, sizeof text, "%lld", (long long)account);
    CFStringRef name = CFStringCreateWithCString(NULL, text, kCFStringEncodingUTF8);
    CFMutableDictionaryRef found = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    if (found && name) {
        CFDictionarySetValue(found, kSecClass, kSecClassGenericPassword);
        CFDictionarySetValue(found, kSecAttrService, CFSTR("Bloodycord session"));
        CFDictionarySetValue(found, kSecAttrAccount, name);
    }
    if (name) CFRelease(name);
    return found;
}

int32_t bloodycord_secret_clear(int64_t account) {
    CFMutableDictionaryRef query = entry(account);
    if (!query) return -1;
    OSStatus status = SecItemDelete(query);
    CFRelease(query);
    return status == errSecSuccess || status == errSecItemNotFound ? 0 : -1;
}

int32_t bloodycord_secret_save(int64_t account, const uint8_t *in, size_t len) {
    if (bloodycord_secret_clear(account) != 0) return -1;
    CFMutableDictionaryRef query = entry(account);
    CFDataRef data = CFDataCreate(NULL, in, (CFIndex)len);
    OSStatus status = errSecParam;
    if (query && data) {
        CFDictionarySetValue(query, kSecValueData, data);
        status = SecItemAdd(query, NULL);
    }
    if (data) CFRelease(data);
    if (query) CFRelease(query);
    return status == errSecSuccess ? 0 : -1;
}

int32_t bloodycord_secret_load(int64_t account, uint8_t *out, size_t cap) {
    CFMutableDictionaryRef query = entry(account);
    if (!query) return -1;
    CFDictionarySetValue(query, kSecReturnData, kCFBooleanTrue);
    CFDictionarySetValue(query, kSecMatchLimit, kSecMatchLimitOne);
    CFTypeRef found = NULL;
    OSStatus status = SecItemCopyMatching(query, &found);
    CFRelease(query);
    if (status == errSecItemNotFound) return 0;
    if (status != errSecSuccess || !found) return -1;
    CFIndex len = CFDataGetLength(found);
    int32_t written = (size_t)len <= cap ? (int32_t)len : -1;
    if (written > 0) memcpy(out, CFDataGetBytePtr(found), (size_t)written);
    CFRelease(found);
    return written;
}

#else

int32_t bloodycord_secret_save(int64_t account, const uint8_t *in, size_t len) { (void)account; (void)in; (void)len; return -1; }
int32_t bloodycord_secret_load(int64_t account, uint8_t *out, size_t cap) { (void)account; (void)out; (void)cap; return -1; }
int32_t bloodycord_secret_clear(int64_t account) { (void)account; return -1; }

#endif
