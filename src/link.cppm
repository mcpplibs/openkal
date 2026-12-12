// openkal.link --- a connection to another program: bytes, messages, and the handles beside them
// (version 0.27, clause 7.22). See the header.
//
// One transport whose shape is chosen when it is opened: a stream (bytes as written, any peer), a
// stream with handles beside its bytes (another program's protocol), messages (openkal's own, with or
// without handles). It replaces openkal.net and openkal.channel; a datagram, which has no
// connection, remains openkal.datagram.
module;
#include <openkal/link.h>
#include <openkal/version.h>

export module openkal.link;
export import openkal.types;
export import openkal.stream;
export import openkal.fs;
import openkal.version;

export using ::kal_link;
export using ::kal_listener;
export using ::kal_place;
export using ::kal_message;

export using ::kal_link_pair;
export using ::kal_link_listen;
export using ::kal_link_accept;
export using ::kal_link_connect;
export using ::kal_link_adopt;
export using ::kal_link_send;
export using ::kal_link_receive;
export using ::kal_link_shutdown;
export using ::kal_link_endpoint;
export using ::kal_link_limits;

static_assert(sizeof(kal_link) == sizeof(kal_uintptr), "clause 7.2");
static_assert(sizeof(kal_listener) == sizeof(kal_uintptr), "clause 7.2");

export namespace kal::link {

using link     = kal_link;
using listener = kal_listener;
using place    = kal_place;
using message  = kal_message;

// A shape, in its own kind so that a property word cannot be passed where a shape is meant.
struct shape_tag;
using shape = kal::props<shape_tag>;
inline constexpr shape stream    {0};
inline constexpr shape handles   {KAL_LINK_HANDLES};
inline constexpr shape messages  {KAL_LINK_MESSAGE};
inline constexpr shape messages_with_handles{KAL_LINK_MESSAGE | KAL_LINK_HANDLES};

struct props_tag;
using props = kal::props<props_tag>;
inline constexpr props ipv6          {KAL_LINK_PROP_IPV6};
inline constexpr props halfclose     {KAL_LINK_PROP_HALFCLOSE};
inline constexpr props address       {KAL_LINK_PROP_ADDRESS};
inline constexpr props stream_handles{KAL_LINK_PROP_STREAM_HANDLES};

inline props properties() { return props{kal_props(KAL_IFACE_LINK)}; }
inline bool  has(props p) { return properties().has(p); }

// A place: a name in a directory, or an endpoint.
inline place at(kal_dir d, const char* name, kal_uintptr len) { return place{sizeof(place), d, name, len, nullptr}; }
inline place at(const kal_endpoint& e) { return place{sizeof(place), kal_dir{}, nullptr, 0, &e}; }

enum class shut { read = KAL_SHUT_READ, write = KAL_SHUT_WRITE, both = KAL_SHUT_BOTH };

struct link_result     { link l; int e; };
struct listener_result { listener l; int e; };
struct pair_result     { link a; link b; int e; };

inline pair_result pair(shape s) {
    link a{}, b{};
    const int e = kal_link_pair(s.bits, &a, &b);
    return { a, b, e };
}
inline listener_result listen(shape s, const place& p) {
    listener l{};
    const int e = kal_link_listen(s.bits, &p, &l);
    return { l, e };
}
inline link_result accept(listener l) {
    link c{};
    const int e = kal_link_accept(l, &c);
    return { c, e };
}
inline link_result connect(shape s, const place& p) {
    link c{};
    const int e = kal_link_connect(s.bits, &p, &c);
    return { c, e };
}
inline link_result adopt(kal_stream st, shape s) {
    link c{};
    const int e = kal_link_adopt(st, s.bits, &c);
    return { c, e };
}
inline int shutdown(link l, shut d) { return kal_link_shutdown(l, static_cast<int>(d)); }

// Where an end is: a listener's own endpoint (the port it was given), a link's own or its peer's.
struct endpoint_result { kal_endpoint ep; int e; };
inline endpoint_result local(listener l) {
    endpoint_result r{};
    r.e = kal_link_endpoint(kal_handle{KAL_KIND_LISTENER, l.h}, KAL_LINK_LOCAL, &r.ep);
    return r;
}
inline endpoint_result local(link l) {
    endpoint_result r{};
    r.e = kal_link_endpoint(kal_handle{KAL_KIND_LINK, l.h}, KAL_LINK_LOCAL, &r.ep);
    return r;
}
inline endpoint_result peer(link l) {
    endpoint_result r{};
    r.e = kal_link_endpoint(kal_handle{KAL_KIND_LINK, l.h}, KAL_LINK_PEER, &r.ep);
    return r;
}

inline void close(link l)     { kal_close(kal_handle{KAL_KIND_LINK, l.h}); }
inline void close(listener l) { kal_close(kal_handle{KAL_KIND_LISTENER, l.h}); }
inline kal_stream stream_of(link l) { return kal_stream_of(kal_handle{KAL_KIND_LINK, l.h}); }

}
