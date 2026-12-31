// The voice server's own part of the end-to-end encryption, for tools/fake_voice.py: it proposes who joins a group.
// Only for checks. It wraps the test helper of Discord's libdave (MIT), which scripts/build-libdave.sh fetches.
#include <cstring>

#include "external_sender.h"

using discord::dave::test::ExternalSender;

static int32_t give(std::vector<uint8_t> const& from, uint8_t* out, size_t cap)
{
    if (from.size() > cap) return -1;
    std::memcpy(out, from.data(), from.size());
    return static_cast<int32_t>(from.size());
}

extern "C" {
void* sender_new(uint64_t group) { return new ExternalSender(1, group); }
void sender_free(void* sender) { delete static_cast<ExternalSender*>(sender); }
int32_t sender_package(void* sender, uint8_t* out, size_t cap) { return give(static_cast<ExternalSender*>(sender)->GetMarshalledExternalSender(), out, cap); }
int32_t sender_add(void* sender, uint32_t epoch, uint8_t const* package, size_t len, uint8_t* out, size_t cap)
{
    try { return give(static_cast<ExternalSender*>(sender)->ProposeAdd(epoch, {package, package + len}), out, cap); } catch (...) { return -1; }
}
/* `commit` gets the first part, whose length comes back, and `welcome` the rest. */
int32_t sender_split(void* sender, uint8_t const* both, size_t len, uint8_t* commit, uint8_t* welcome, size_t cap, int32_t* rest)
{
    try {
        auto [first, second] = static_cast<ExternalSender*>(sender)->SplitCommitWelcome({both, both + len});
        *rest = give(second, welcome, cap);
        return give(first, commit, cap);
    } catch (...) { return -1; }
}
}
