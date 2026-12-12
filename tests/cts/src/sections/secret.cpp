module okc.secret;

import openkal.types;
import openkal.secret;
import openkal.env;
import openkal.random;
import okc.report;
import okc.spec;

namespace okc::secret {

#ifdef MCPP_FEATURE_SECRET
namespace {

// THE STORE IS THE USER'S, SO WRITING INTO IT IS ASKED FOR, NOT ASSUMED.
//
// Every other section works on what the suite makes itself --- names in its
// working directory, programs it starts. A secret store is the user's own: the
// one their other programs keep their credentials in. A suite run by hand on a
// developer's machine does not write into it unless told to; a run in CI sets
// OPENKAL_CONFORMANCE_SECRET=1 over a store made for the run (a private session
// bus on Linux) or a machine that exists for the run (macOS, Windows). Without
// it, the observations that write nothing are made and the rest are reported as
// not made, with this reason.
bool may_write() {
    char v[8];
    const kal_intptr n = kal_env_var("OPENKAL_CONFORMANCE_SECRET", 26, v, sizeof v);
    return n == 1 && v[0] == '1';
}

kal_uintptr length_of(const char* s) {
    kal_uintptr n = 0;
    while (s[n]) ++n;
    return n;
}

bool same(const unsigned char* a, const unsigned char* b, kal_uintptr n) {
    for (kal_uintptr i = 0; i < n; ++i)
        if (a[i] != b[i]) return false;
    return true;
}

// An account no other run uses: "cts-" and sixteen hexadecimal digits from the
// environment's source. Two runs on one machine --- two toolchains of one CI
// job, a developer's run beside it --- never name one secret.
struct name { char text[32]; kal_uintptr len; };

bool unique_account(name& out, const char* prefix) {
    unsigned char r[8];
    if (kal_random_fill(r, sizeof r) != kal_ok) return false;
    static const char hex[] = "0123456789abcdef";
    kal_uintptr n = 0;
    for (const char* p = prefix; *p; ++p) out.text[n++] = *p;
    for (unsigned char b : r) { out.text[n++] = hex[b >> 4]; out.text[n++] = hex[b & 15]; }
    out.len = n;
    return true;
}

const char service[] = "openkal-conformance";
const kal_uintptr service_len = sizeof service - 1;

int put(kal_secret_store s, const name& a, const void* p, kal_uintptr n) {
    return kal_secret_put(s, service, service_len, a.text, a.len, p, n);
}
kal_intptr get(kal_secret_store s, const name& a, void* p, kal_uintptr n) {
    return kal_secret_get(s, service, service_len, a.text, a.len, p, n);
}
int remove(kal_secret_store s, const name& a) {
    return kal_secret_remove(s, service, service_len, a.text, a.len);
}

// The observations that write nothing: a name the interface does not admit is
// refused by every operation, before the store is reached.
void refusals(kal_secret_store s) {
    unsigned char buf[4];
    char long_part[kal::secret::name_max + 1];
    for (char& c : long_part) c = 'n';
    const char control[] = "a\nb";
    const char not_utf8[] = "a\xff" "b";
    const char overlong[] = "\xc0\xaf";          // '/' in two bytes: not UTF-8
    struct bad { const char* p; kal_uintptr n; const char* what; };
    const bad bads[] = {
        { "", 0, "an empty part of a name is kal_err_invalid to put, get and remove" },
        { long_part, sizeof long_part, "a part longer than KAL_SECRET_NAME_MAX is kal_err_invalid to put, get and remove" },
        { control, 3, "a part holding a control character is kal_err_invalid to put, get and remove" },
        { not_utf8, 3, "a part that is not UTF-8 is kal_err_invalid to put, get and remove" },
        { overlong, 2, "a part in an overlong encoding is kal_err_invalid to put, get and remove" },
    };
    for (const bad& b : bads) {
        const bool refused =
            kal_secret_put(s, b.p, b.n, "a", 1, "x", 1) == kal_err_invalid &&
            kal_secret_put(s, "s", 1, b.p, b.n, "x", 1) == kal_err_invalid &&
            kal_secret_get(s, b.p, b.n, "a", 1, buf, sizeof buf) == -kal_err_invalid &&
            kal_secret_get(s, "s", 1, b.p, b.n, buf, sizeof buf) == -kal_err_invalid &&
            kal_secret_remove(s, b.p, b.n, "a", 1) == kal_err_invalid &&
            kal_secret_remove(s, "s", 1, b.p, b.n) == kal_err_invalid;
        observe(kind::behaviour, refused, b.what);
    }
    // The longest part admitted is admitted: the refusal above is the length's,
    // not a bound below it. A get of a name nobody wrote is not_found, which
    // also shows the store was reached rather than the name refused.
    const kal_intptr r = kal_secret_get(s, service, service_len, long_part, kal::secret::name_max, buf, sizeof buf);
    observe(kind::behaviour, r == -kal_err_not_found,
            "a part of exactly KAL_SECRET_NAME_MAX bytes is admitted (a name nobody wrote is kal_err_not_found)");
}

void round_trips(kal_secret_store s) {
    name a{}, b{}, utf{};
    if (!unique_account(a, "cts-") || !unique_account(b, "cts-") || !unique_account(utf, "名-")) {
        unobserved(kind::behaviour, "the round trips", "the environment's source gave no unique name");
        return;
    }

    // Put, then get: the bytes come back as they went in, with the length.
    const char first[] = "first secret";
    unsigned char buf[kal::secret::min_capacity];
    observe(kind::behaviour, put(s, a, first, sizeof first - 1) == kal_ok, "a secret is put");
    kal_intptr r = get(s, a, buf, sizeof buf);
    observe(kind::behaviour, r == (kal_intptr)(sizeof first - 1) &&
                                 same(buf, (const unsigned char*)first, sizeof first - 1),
            "the secret put is the secret got, with its length");

    // The counting shape: a capacity of zero answers the length and writes
    // nothing; a short buffer receives what fits and the whole length.
    for (auto& c : buf) c = 0xA5;
    r = get(s, a, buf, 0);
    observe(kind::behaviour, r == (kal_intptr)(sizeof first - 1) && buf[0] == 0xA5,
            "a capacity of zero answers the length and writes nothing");
    r = get(s, a, buf, 5);
    observe(kind::behaviour, r == (kal_intptr)(sizeof first - 1) && same(buf, (const unsigned char*)first, 5) &&
                                 buf[5] == 0xA5,
            "a short buffer receives what fits, and the whole length is answered");

    // A put replaces what the name had.
    const char second[] = "second";
    observe(kind::behaviour, put(s, a, second, sizeof second - 1) == kal_ok, "a second put to one name succeeds");
    r = get(s, a, buf, sizeof buf);
    observe(kind::behaviour, r == (kal_intptr)(sizeof second - 1) && same(buf, (const unsigned char*)second, sizeof second - 1),
            "a put replaces what the name had");

    // The bytes are not interpreted: a zero byte, a byte that is not text, and
    // nothing at all are kept as they are.
    const unsigned char binary[] = { 'a', 0, 0xff, 0x80, '\n', 'z' };
    observe(kind::behaviour, put(s, a, binary, sizeof binary) == kal_ok, "a secret of any bytes is put");
    r = get(s, a, buf, sizeof buf);
    observe(kind::behaviour, r == (kal_intptr)sizeof binary && same(buf, binary, sizeof binary),
            "a zero byte, a byte that is not text and a newline come back as they went in");
    observe(kind::behaviour, put(s, a, buf, 0) == kal_ok, "an empty secret is put");
    r = get(s, a, buf, sizeof buf);
    observe(kind::behaviour, r == 0, "an empty secret is got, with the length zero");

    // KAL_SECRET_MIN_CAPACITY bytes are kept by every implementation.
    unsigned char big[kal::secret::min_capacity];
    for (kal_uintptr i = 0; i < sizeof big; ++i) big[i] = (unsigned char)(i * 7 + 3);
    observe(kind::behaviour, put(s, a, big, sizeof big) == kal_ok, "a secret of KAL_SECRET_MIN_CAPACITY bytes is put");
    for (auto& c : buf) c = 0;
    r = get(s, a, buf, sizeof buf);
    observe(kind::behaviour, r == (kal_intptr)sizeof big && same(buf, big, sizeof big),
            "a secret of KAL_SECRET_MIN_CAPACITY bytes comes back whole");

    // Names are UTF-8 text.
    observe(kind::behaviour, put(s, utf, "u", 1) == kal_ok, "a name of UTF-8 text beyond ASCII is admitted");
    r = get(s, utf, buf, sizeof buf);
    observe(kind::behaviour, r == 1 && buf[0] == 'u', "a secret under such a name is got");

    // Another store, opened beside the first, reads what the first put: the
    // secret is the store's, not the handle's.
    kal_secret_store other{};
    if (kal_secret_open(&other) == kal_ok) {
        observe(kind::behaviour, put(s, b, "beside", 6) == kal_ok, "a secret is put through the first store");
        r = kal_secret_get(other, service, service_len, b.text, b.len, buf, sizeof buf);
        observe(kind::behaviour, r == 6 && same(buf, (const unsigned char*)"beside", 6),
                "a store opened beside it reads that secret");
        kal::secret::close(other);
    } else {
        unobserved(kind::behaviour, "a second store reads the first's secret", "a second open did not succeed");
    }

    // Two pairs whose parts joined with a separator would be one string are two
    // names: an environment that identifies a secret by one string refuses the
    // second (kal_err_exists) rather than replacing the first.
    {
        name tail{};
        unique_account(tail, "");
        char s1[64], a2[64];
        kal_uintptr n1 = 0, n2 = 0;
        for (const char* p = "openkal-conformance:x"; *p; ++p) s1[n1++] = *p;
        for (const char* p = "x:"; *p; ++p) a2[n2++] = *p;
        for (kal_uintptr i = 0; i < tail.len; ++i) a2[n2++] = tail.text[i];
        // (service "openkal-conformance:x", account tail) and
        // (service "openkal-conformance", account "x:" tail).
        const int p1 = kal_secret_put(s, s1, n1, tail.text, tail.len, "one", 3);
        const int p2 = kal_secret_put(s, service, service_len, a2, n2, "two", 3);
        observe(kind::behaviour, p1 == kal_ok && (p2 == kal_ok || p2 == kal_err_exists),
                "of two pairs that one string could name, the second is put or refused with kal_err_exists");
        r = kal_secret_get(s, s1, n1, tail.text, tail.len, buf, sizeof buf);
        observe(kind::behaviour, r == 3 && same(buf, (const unsigned char*)"one", 3),
                "the first pair's secret is not replaced by the second's");
        r = kal_secret_get(s, service, service_len, a2, n2, buf, sizeof buf);
        observe(kind::behaviour, p2 == kal_ok ? (r == 3 && same(buf, (const unsigned char*)"two", 3)) : r == -kal_err_not_found,
                "the second pair reads its own secret, or none where it was refused");
        kal_secret_remove(s, s1, n1, tail.text, tail.len);
        if (p2 == kal_ok) kal_secret_remove(s, service, service_len, a2, n2);
    }

    // Removal, and a name with nothing under it.
    observe(kind::behaviour, remove(s, a) == kal_ok, "a secret is removed");
    observe(kind::behaviour, get(s, a, buf, sizeof buf) == -kal_err_not_found, "a removed secret is kal_err_not_found");
    observe(kind::behaviour, remove(s, a) == kal_err_not_found, "removing a name with no secret is kal_err_not_found");
    remove(s, b);
    remove(s, utf);
    for (auto& c : buf) c = 0;
    for (auto& c : big) c = 0;
}

}  // namespace
#endif

void run() {
    heading("openkal.secret");
#ifndef MCPP_FEATURE_SECRET
    unobserved(kind::behaviour, "openkal.secret", "the interface was not selected");
    return;
#else
    kal_secret_store s{};
    const int rc = kal_secret_open(&s);
    observe(kind::behaviour,
            rc == kal_ok || rc == kal_err_not_found || rc == kal_err_again || rc == kal_err_permission,
            "opening the store answers it, or that there is none, that it needs a person, or that it is refused");
    if (rc != kal_ok) {
        const char* why = rc == kal_err_not_found ? "the environment keeps no store for this user now"
                        : rc == kal_err_again     ? "the store needs a person (locked, or nowhere to keep a secret yet)"
                                                  : "the store was not opened";
        unobserved(kind::behaviour, "the operations upon a store", why);
        return;
    }
    refusals(s);
    if (may_write()) round_trips(s);
    else unobserved(kind::behaviour, "the round trips through the store",
                    "the store is this user's own; set OPENKAL_CONFORMANCE_SECRET=1 to let the suite write into it");
    kal::secret::close(s);
#endif
}

}  // namespace okc::secret
