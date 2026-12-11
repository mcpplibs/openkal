// openkal.channel --- a pair of endpoints that carries messages, each of bytes
// and of the handles sent with them (version 0.26.3, clause 7.22, clause 11
// entry 70). See the header.
//
// ITS OWN INTERFACE, AND OPTIONAL. A program that speaks a protocol to a
// service passes handles as well as bytes; an environment with one program, or
// none it could pass a handle to, has no channel to give, and clause 6.1 says so
// by the absence of these names.
module;
#include <openkal/channel.h>

export module openkal.channel;
export import openkal.types;
export import openkal.stream;
export import openkal.fs;

export using ::kal_channel;
export using ::kal_carried;
export using ::kal_channel_listener;

export using ::kal_channel_pair;
export using ::kal_channel_send;
export using ::kal_channel_receive;
export using ::kal_channel_close;
export using ::kal_channel_limits;
export using ::kal_channel_stream;
export using ::kal_channel_adopt;
export using ::kal_channel_listen_at;
export using ::kal_channel_accept;
export using ::kal_channel_connect_at;
export using ::kal_channel_listener_close;

static_assert(sizeof(kal_channel) == sizeof(kal_uintptr), "clause 7.2");
static_assert(sizeof(kal_channel_listener) == sizeof(kal_uintptr), "clause 7.2");

export namespace kal::channel {

using endpoint = kal_channel;
using carried  = kal_carried;
using listener = kal_channel_listener;

inline constexpr kal_uintptr carry_stream  = KAL_CARRY_STREAM;
inline constexpr kal_uintptr carry_dir     = KAL_CARRY_DIR;
inline constexpr kal_uintptr carry_file    = KAL_CARRY_FILE;
inline constexpr kal_uintptr carry_channel = KAL_CARRY_CHANNEL;

}  // namespace kal::channel
