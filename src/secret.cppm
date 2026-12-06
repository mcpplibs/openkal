// openkal.secret --- a secret the environment keeps for the user the program
// runs as (version 0.26.2, clause 11 entry 67).
//
// ITS OWN INTERFACE, AND OPTIONAL. Every hosted system keeps such secrets for
// its user; an environment without users --- a firmware, a page of the Web, a
// single-task system --- has no store to give, and clause 6.1 expresses that by
// the absence of these names. An image that may run under a loader without
// them imports them weakly (clause 12.2) and asks whether they were bound.
//
// THE STORE IS OPENED, BECAUSE ITS PRESENCE IS A FACT OF THE SESSION: a desktop
// session has one and a remote shell may not, and that is a different fact from
// whether a secret is in it. `open` reports the first, `get` the second; both
// spell their absence kal_err_not_found, at different calls. See the header.
module;
#include <openkal/secret.h>

export module openkal.secret;
export import openkal.types;

export using ::kal_secret_store;

export using ::kal_secret_open;
export using ::kal_secret_close;
export using ::kal_secret_put;
export using ::kal_secret_get;
export using ::kal_secret_remove;

static_assert(sizeof(kal_secret_store) == sizeof(kal_uintptr), "clause 7.2");

export namespace kal::secret {

using store = kal_secret_store;

inline constexpr kal_uintptr name_max     = KAL_SECRET_NAME_MAX;
inline constexpr kal_uintptr min_capacity = KAL_SECRET_MIN_CAPACITY;

struct open_result { store s; int e; };

inline open_result open() {
    store s{};
    const int e = kal_secret_open(&s);
    return { s, e };
}

inline void close(store s) { kal_secret_close(s); }

}
