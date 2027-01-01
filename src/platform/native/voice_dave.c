/* Discord's end-to-end encryption for calls (DAVE), through Discord's own libdave.
 *
 * libdave.h is libdave's C header (MIT). The library is opened at run time: a system without it keeps the
 * rest of the app, and calls say what is missing. libdave writes key packages and proposals to its log,
 * so its log goes nowhere. One session keeps the encryptor and one decryptor for each person. */
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#if defined(__linux__) || defined(_WIN32) || defined(__APPLE__)

#include <stdio.h>
#ifdef _WIN32
#include <windows.h>
#define DAVE_EXPORT
#else
#include <dlfcn.h>
#endif
#ifdef __linux__
#include <unistd.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#endif

#include "libdave.h"

#define CALLS(X) \
    X(daveMaxSupportedProtocolVersion) X(daveFree) X(daveSetLogSinkCallback) \
    X(daveSessionCreate) X(daveSessionDestroy) X(daveSessionInit) X(daveSessionReset) \
    X(daveSessionSetExternalSender) X(daveSessionAddRecognizedUser) X(daveSessionRemoveRecognizedUser) \
    X(daveSessionProcessProposals) X(daveSessionProcessCommit) X(daveSessionProcessWelcome) \
    X(daveSessionGetMarshalledKeyPackage) X(daveSessionGetKeyRatchet) X(daveKeyRatchetDestroy) \
    X(daveCommitResultIsFailed) X(daveCommitResultIsIgnored) X(daveCommitResultDestroy) X(daveWelcomeResultDestroy) \
    X(daveEncryptorCreate) X(daveEncryptorDestroy) X(daveEncryptorSetKeyRatchet) X(daveEncryptorSetPassthroughMode) \
    X(daveEncryptorAssignSsrcToCodec) X(daveEncryptorEncrypt) \
    X(daveDecryptorCreate) X(daveDecryptorDestroy) X(daveDecryptorTransitionToKeyRatchet) \
    X(daveDecryptorTransitionToPassthroughMode) X(daveDecryptorDecrypt)

static struct {
#define FIELD(name) __typeof__(&name) name;
    CALLS(FIELD)
#undef FIELD
} dave;

static void silent(DAVELoggingSeverity severity, const char *file, int line, const char *message) {
    (void)severity; (void)file; (void)line; (void)message;
}

#ifdef _WIN32

/* Only beside the program and in Windows' own folder, never where the person happens to be. */
static void *open_library(void) { return (void *)LoadLibraryExA("libdave.dll", NULL, LOAD_LIBRARY_SEARCH_APPLICATION_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32); }
static void *find_call(void *library, const char *name) { return (void *)GetProcAddress((HMODULE)library, name); }
static void close_library(void *library) { FreeLibrary((HMODULE)library); }

#else

#ifdef __APPLE__
#define LIBRARY "libdave.dylib"
#else
#define LIBRARY "libdave.so"
#endif

static void *find_call(void *library, const char *name) { return dlsym(library, name); }
static void close_library(void *library) { dlclose(library); }

/* Beside the program, or where a package puts it. */
static void *open_library(void) {
    void *library = NULL;
    char self[3072], path[4096];
#ifdef __APPLE__
    uint32_t room = sizeof self;
    if (_NSGetExecutablePath(self, &room)) return NULL;
#else
    library = dlopen(LIBRARY, RTLD_NOW | RTLD_LOCAL);
    if (library) return library;
    ssize_t n = readlink("/proc/self/exe", self, sizeof self - 1);
    if (n <= 0) return NULL;
    self[n] = 0;
#endif
    char *slash = strrchr(self, '/');
    if (!slash) return NULL;
    *slash = 0;
    static const char *const places[] = {LIBRARY, "lib/" LIBRARY, "../lib/bloodycord/" LIBRARY, "../Frameworks/" LIBRARY};
    for (size_t i = 0; i < sizeof places / sizeof *places && !library; i++) {
        snprintf(path, sizeof path, "%s/%s", self, places[i]);
        library = dlopen(path, RTLD_NOW | RTLD_LOCAL);
    }
    return library;
}

#endif

/* Only the voice worker calls this, so it needs no lock. */
static int load(void) {
    static int state;
    if (state) return state > 0;
    state = -1;
    void *library = open_library();
    if (!library) return 0;
#define FIND(name) \
    *(void **)&dave.name = find_call(library, #name); \
    if (!dave.name) { close_library(library); return 0; }
    CALLS(FIND)
#undef FIND
    dave.daveSetLogSinkCallback(silent);
    state = 1;
    return 1;
}

struct person { uint64_t id; DAVEDecryptorHandle decryptor; struct person *next; };

struct group {
    uint64_t id, self;
    DAVESessionHandle session;
    DAVEEncryptorHandle encryptor;
    struct person *people;
};

int32_t bloodycord_dave_version(void) { return load() ? dave.daveMaxSupportedProtocolVersion() : 0; }

static void name_of(uint64_t id, char out[24]) { snprintf(out, 24, "%llu", (unsigned long long)id); }

void *bloodycord_dave_new(uint64_t id, uint64_t self) {
    if (!load()) return NULL;
    struct group *group = calloc(1, sizeof *group);
    if (!group) return NULL;
    group->id = id;
    group->self = self;
    group->session = dave.daveSessionCreate(NULL, "", NULL, NULL);
    group->encryptor = dave.daveEncryptorCreate();
    if (!group->session || !group->encryptor) {
        if (group->session) dave.daveSessionDestroy(group->session);
        if (group->encryptor) dave.daveEncryptorDestroy(group->encryptor);
        free(group);
        return NULL;
    }
    return group;
}

static void drop(struct person *person) {
    dave.daveDecryptorDestroy(person->decryptor);
    free(person);
}

void bloodycord_dave_free(void *handle) {
    struct group *group = handle;
    while (group->people) {
        struct person *next = group->people->next;
        drop(group->people);
        group->people = next;
    }
    dave.daveEncryptorDestroy(group->encryptor);
    dave.daveSessionDestroy(group->session);
    free(group);
}

/* Starts a new group with this protocol version, and gives the key package to send. */
int32_t bloodycord_dave_start(void *handle, int32_t version, uint8_t *out, size_t cap) {
    struct group *group = handle;
    char self[24];
    name_of(group->self, self);
    dave.daveSessionInit(group->session, (uint16_t)version, group->id, self);
    uint8_t *bytes = NULL;
    size_t len = 0;
    dave.daveSessionGetMarshalledKeyPackage(group->session, &bytes, &len);
    int32_t written = -1;
    if (bytes && len && len <= cap) {
        memcpy(out, bytes, len);
        written = (int32_t)len;
    }
    if (bytes) dave.daveFree(bytes);
    return written;
}

void bloodycord_dave_sender(void *handle, const uint8_t *in, size_t len) {
    dave.daveSessionSetExternalSender(((struct group *)handle)->session, in, len);
}

static struct person *find(struct group *group, uint64_t id) {
    for (struct person *person = group->people; person; person = person->next)
        if (person->id == id) return person;
    return NULL;
}

/* Gives one person's decryptor the key of the group as it is now. */
static void rekey(struct group *group, struct person *person) {
    char name[24];
    name_of(person->id, name);
    DAVEKeyRatchetHandle ratchet = dave.daveSessionGetKeyRatchet(group->session, name);
    if (!ratchet) return;
    dave.daveDecryptorTransitionToKeyRatchet(person->decryptor, ratchet);
    dave.daveDecryptorTransitionToPassthroughMode(person->decryptor, false);
    dave.daveKeyRatchetDestroy(ratchet);
}

/* Someone the voice server says is in the call, or no longer is. */
int32_t bloodycord_dave_person(void *handle, uint64_t id, int32_t here) {
    struct group *group = handle;
    if (id == group->self) return 0;
    char name[24];
    name_of(id, name);
    if (!here) {
        dave.daveSessionRemoveRecognizedUser(group->session, name);
        for (struct person **at = &group->people; *at; at = &(*at)->next)
            if ((*at)->id == id) {
                struct person *gone = *at;
                *at = gone->next;
                drop(gone);
                break;
            }
        return 0;
    }
    dave.daveSessionAddRecognizedUser(group->session, name);
    if (find(group, id)) return 0;
    struct person *person = calloc(1, sizeof *person);
    if (!person) return -1;
    person->id = id;
    person->decryptor = dave.daveDecryptorCreate();
    if (!person->decryptor) {
        free(person);
        return -1;
    }
    person->next = group->people;
    group->people = person;
    return 0;
}

/* The commit, and its welcome, that answer these proposals. 0 when there is nothing to send. */
int32_t bloodycord_dave_proposals(void *handle, const uint8_t *in, size_t len, uint8_t *out, size_t cap) {
    uint8_t *bytes = NULL;
    size_t made = 0;
    dave.daveSessionProcessProposals(((struct group *)handle)->session, in, len, &bytes, &made);
    int32_t written = 0;
    if (bytes && made) {
        written = made <= cap ? (int32_t)made : -1;
        if (written > 0) memcpy(out, bytes, made);
    }
    if (bytes) dave.daveFree(bytes);
    return written;
}

/* 0 joined, 1 not for this group yet, -1 refused. */
int32_t bloodycord_dave_commit(void *handle, const uint8_t *in, size_t len) {
    DAVECommitResultHandle result = dave.daveSessionProcessCommit(((struct group *)handle)->session, in, len);
    if (!result) return -1;
    int32_t status = dave.daveCommitResultIsFailed(result) ? -1 : dave.daveCommitResultIsIgnored(result) ? 1 : 0;
    dave.daveCommitResultDestroy(result);
    return status;
}

int32_t bloodycord_dave_welcome(void *handle, const uint8_t *in, size_t len) {
    DAVEWelcomeResultHandle result = dave.daveSessionProcessWelcome(((struct group *)handle)->session, in, len);
    if (!result) return -1;
    dave.daveWelcomeResultDestroy(result);
    return 0;
}

/* Lets the others' next keys in. Their old ones hold for a few seconds more. Version 0 lets plain frames in. */
void bloodycord_dave_receive(void *handle, int32_t version) {
    struct group *group = handle;
    for (struct person *person = group->people; person; person = person->next) {
        if (version) rekey(group, person);
        else dave.daveDecryptorTransitionToPassthroughMode(person->decryptor, true);
    }
}

/* Sends with this account's own next key from now on. */
int32_t bloodycord_dave_send(void *handle, int32_t version, uint32_t ssrc) {
    struct group *group = handle;
    if (!version) {
        dave.daveEncryptorSetPassthroughMode(group->encryptor, true);
        return 0;
    }
    char self[24];
    name_of(group->self, self);
    DAVEKeyRatchetHandle ratchet = dave.daveSessionGetKeyRatchet(group->session, self);
    if (!ratchet) return -1;
    dave.daveEncryptorAssignSsrcToCodec(group->encryptor, ssrc, DAVE_CODEC_OPUS);
    dave.daveEncryptorSetKeyRatchet(group->encryptor, ratchet);
    dave.daveEncryptorSetPassthroughMode(group->encryptor, false);
    dave.daveKeyRatchetDestroy(ratchet);
    return 0;
}

int32_t bloodycord_dave_encrypt(void *handle, uint32_t ssrc, const uint8_t *in, size_t len, uint8_t *out, size_t cap) {
    size_t written = 0;
    if (dave.daveEncryptorEncrypt(((struct group *)handle)->encryptor, DAVE_MEDIA_TYPE_AUDIO, ssrc, in, len, out, cap, &written) !=
        DAVE_ENCRYPTOR_RESULT_CODE_SUCCESS) return -1;
    return (int32_t)written;
}

int32_t bloodycord_dave_decrypt(void *handle, uint64_t id, const uint8_t *in, size_t len, uint8_t *out, size_t cap) {
    struct person *person = find(handle, id);
    size_t written = 0;
    if (!person || dave.daveDecryptorDecrypt(person->decryptor, DAVE_MEDIA_TYPE_AUDIO, in, len, out, cap, &written) !=
                       DAVE_DECRYPTOR_RESULT_CODE_SUCCESS) return -1;
    return (int32_t)written;
}

#else

int32_t bloodycord_dave_version(void) { return 0; }
void *bloodycord_dave_new(uint64_t id, uint64_t self) { (void)id; (void)self; return NULL; }
void bloodycord_dave_free(void *g) { (void)g; }
int32_t bloodycord_dave_start(void *g, int32_t v, uint8_t *out, size_t cap) { (void)g; (void)v; (void)out; (void)cap; return -1; }
void bloodycord_dave_sender(void *g, const uint8_t *in, size_t len) { (void)g; (void)in; (void)len; }
int32_t bloodycord_dave_person(void *g, uint64_t id, int32_t here) { (void)g; (void)id; (void)here; return -1; }
int32_t bloodycord_dave_proposals(void *g, const uint8_t *in, size_t len, uint8_t *out, size_t cap) { (void)g; (void)in; (void)len; (void)out; (void)cap; return -1; }
int32_t bloodycord_dave_commit(void *g, const uint8_t *in, size_t len) { (void)g; (void)in; (void)len; return -1; }
int32_t bloodycord_dave_welcome(void *g, const uint8_t *in, size_t len) { (void)g; (void)in; (void)len; return -1; }
void bloodycord_dave_receive(void *g, int32_t v) { (void)g; (void)v; }
int32_t bloodycord_dave_send(void *g, int32_t v, uint32_t ssrc) { (void)g; (void)v; (void)ssrc; return -1; }
int32_t bloodycord_dave_encrypt(void *g, uint32_t ssrc, const uint8_t *in, size_t len, uint8_t *out, size_t cap) { (void)g; (void)ssrc; (void)in; (void)len; (void)out; (void)cap; return -1; }
int32_t bloodycord_dave_decrypt(void *g, uint64_t id, const uint8_t *in, size_t len, uint8_t *out, size_t cap) { (void)g; (void)id; (void)in; (void)len; (void)out; (void)cap; return -1; }

#endif
