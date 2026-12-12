module okc.task;

import openkal.version;
import openkal.macros;
import openkal.types;
import openkal.task;
import openkal.time;
import okc.atomic;
import okc.report;
import okc.spec;

namespace okc::task {
namespace {

#ifdef MCPP_FEATURE_TASK

// A mutex, built here from the suspension primitive.
//
// openkal has no mutex, deliberately: a mutex is a construction above the
// primitive rather than a facility of the boundary, and an interface offering
// one would oblige an implementation whose environment has no kernel mutex to
// construct one. This is the construction, and its being twenty lines is the
// evidence for the decomposition.
//
// Three states rather than two. A mutex that recorded only "held" and "free"
// would have to wake a waiter on every release, because it could not know
// whether one existed; the third state records that one does.
struct mutex {
    volatile kal_u32 state = 0;   // 0 free, 1 held, 2 held and wanted

    void lock() {
        kal_u32 expected = 0;
        if (compare_exchange(&state, expected, 1u)) return;
        for (;;) {
            const kal_u32 previous = exchange(&state, 2u);
            if (previous == 0) return;
            kal_task_wait(const_cast<const kal_u32*>(&state), 2u, 0);
        }
    }

    void unlock() {
        if (exchange(&state, 0u) == 2u) {
            kal_uintptr woken = 0;
            kal_task_wake(const_cast<const kal_u32*>(&state), 1, &woken);
        }
    }
};

mutex           g_mutex;
volatile long long g_counter = 0;
constexpr int   kContexts   = 4;
constexpr int   kIncrements = 20000;

void increment(void*) {
    for (int i = 0; i < kIncrements; ++i) {
        g_mutex.lock();
        g_counter = g_counter + 1;      // deliberately not atomic: the mutex is under test
        g_mutex.unlock();
    }
}

volatile kal_u32 g_word = 0;
volatile int             g_ran  = 0;
kal_uintptr              g_identity = 0;

void sets_the_word(void*) {
    g_identity = kal_task_current();
    store_release(&g_ran, 1);
    store_release(&g_word, 1u);
    kal_uintptr woken = 0;
    kal_task_wake(const_cast<const kal_u32*>(&g_word), 1, &woken);
}

thread_local int g_per_context = 0;
volatile int     g_saw = -1;

void records_its_own(void*) {
    g_per_context = 7;
    store_release(&g_saw, g_per_context);
}

void does_nothing(void*) { }

// Every context records the identity openkal gave it, so that the identities can
// be compared with each other rather than each with the starting one.
constexpr int    kIdentities = 4;
kal_uintptr      g_identities[kIdentities];
volatile kal_u32 g_next_identity = 0;

void records_its_identity(void*) {
    kal_u32 slot = 0;
    do { slot = load_acquire(&g_next_identity); }
    while (slot < kIdentities && !compare_exchange(&g_next_identity, slot, slot + 1));
    if (slot < kIdentities) g_identities[slot] = kal_task_current();
}

// Whether one reported region contains a given address, and whether it is a
// region at all: not empty, and not wrapping the end of the address space.
//
// THESE THREE ARE THE WHOLE OF WHAT A CALLER CAN CHECK FROM WHERE IT STANDS,
// and they are what the defect that produced this operation violated. The
// range musl's implementation reported above this specification named a page of
// the port's auxiliary vector for one context and a mapping the context never
// ran on for another; both were plausible numbers and neither contained the
// caller's own stack.
int holds(kal_uintptr at, int e, void* base, kal_uintptr size) {
    const kal_uintptr b = reinterpret_cast<kal_uintptr>(base);
    return e == kal_ok && size != 0 && b + size > b && at >= b && at - b < size;
}

volatile int g_self_holds  = -1;
volatile int g_self_stable = -1;

// A started context asks about itself, from inside itself. The address of a
// local is on its own stack, and taking that address is what makes the
// compiler keep the variable in the frame rather than in a register.
void asks_about_itself(void*) {
    char here = 0;
    const kal_uintptr at = reinterpret_cast<kal_uintptr>(&here);

    void* base = nullptr;
    kal_uintptr size = 0;
    const int e = kal_task_stack(&base, &size);

    void* base_again = nullptr;
    kal_uintptr size_again = 0;
    const int e_again = kal_task_stack(&base_again, &size_again);

    store_release(&g_self_holds, holds(at, e, base, size));
    store_release(&g_self_stable,
                  e_again == kal_ok && base_again == base && size_again == size);
}

volatile int g_sized_holds  = -1;
volatile int g_sized_room   = -1;

// A recursion whose frames are touched one after another, so that an
// environment which grows a stack a page at a time is given every page in
// order. It is not a tail call, and it is reached through a pointer the compiler
// cannot see through, so neither inlining nor the elimination of the frames
// removes what it measures.
long recurse(long n);
long (*volatile g_recurse)(long) = recurse;
long recurse(long n) {
    volatile char pad[1000];
    pad[0] = static_cast<char>(n);
    if (n == 0) return 0;
    return g_recurse(n - 1) + pad[0];
}

constexpr kal_uintptr kSizedAsk = 4u * 1024u * 1024u;

// THE PROPERTY A CALLER RELIES ON IS ROOM, AND THE SIZE REPORTED IS HOW IT IS
// NAMED. So both are observed: the region the context is told of is at least
// what was asked for and contains the context, and a recursion of three
// quarters of the request completes.
void asks_for_room(void*) {
    char here = 0;
    const kal_uintptr at = reinterpret_cast<kal_uintptr>(&here);
    void* base = nullptr;
    kal_uintptr size = 0;
    const int e = kal_task_stack(&base, &size);
    store_release(&g_sized_holds, holds(at, e, base, size) && size >= kSizedAsk);
    g_recurse(static_cast<long>(kSizedAsk / 4 * 3 / 1024));
    store_release(&g_sized_room, 1);
}

#endif

#ifdef MCPP_FEATURE_TASK
int g_priority[4] = { -1, -1, -1, -1 };
void sets_its_priority(void*) {
    g_priority[0] = kal_task_set_priority(kal::task::claim::background);
    g_priority[1] = kal_task_set_priority(kal::task::claim::low);
    g_priority[2] = kal_task_set_priority(kal::task::claim::standard);
    g_priority[3] = kal_task_set_priority(7);
}
#endif

}  // namespace

void run() {
    heading("openkal.task");
#ifndef MCPP_FEATURE_TASK
    unobserved(kind::behaviour, "openkal.task", "the interface was not selected");
    return;
#else
    claim("kal_props(kal::macros::KAL_IFACE_TASK_M)", kal_props(kal::macros::KAL_IFACE_TASK_M));

    // A context runs, and the context that started it can tell that it did.
    {
        kal_task t{};
        const int e = kal_task_start(sets_the_word, nullptr, &t);
        observe(kind::behaviour, e == kal_ok, "an execution context starts");
        if (e == kal_ok) {
            // The suspension primitive. The comparison and the suspension occur
            // without an intervening opportunity for the value to change
            // unobserved, which is what a caller cannot construct for itself
            // and is the whole reason the operation exists. The loop
            // re-examines the condition after waking, because waking is
            // permitted to be spurious.
            while (load_acquire(&g_word) == 0)
                kal_task_wait(const_cast<const kal_u32*>(&g_word), 0u, 0);
            observe(kind::behaviour, load_acquire(&g_ran) == 1,
                    "the started context ran");
            observe(kind::behaviour, kal_task_join(t) == kal_ok, "the context is awaited");
            observe(kind::behaviour, g_identity != kal_task_current(),
                    "a started context has an identity distinct from the starting one");
            // Zero is the value an implementation reaches by not answering, and
            // a consumer keyed on the identity reads it as "no entry" however
            // many times it is written. An implementation that returned zero for
            // every started context satisfied the observation above --- zero
            // differs from the starting context's identity --- and satisfied
            // nothing a consumer needs.
            observe(kind::behaviour, g_identity != 0,
                    "the identity of a started context is not zero");
        }
    }

    // The region the calling context stands on, asked from where it stands.
    //
    // A RANGE THAT DOES NOT CONTAIN THE CALLER'S OWN STACK IS THE DEFECT THIS
    // OPERATION EXISTS TO REMOVE, and containment is therefore the observation
    // rather than the shape of the numbers. Every implementation that answers a
    // plausible range and not the caller's one holds all of the others below.
    {
        char here = 0;
        const kal_uintptr at = reinterpret_cast<kal_uintptr>(&here);

        void* base = nullptr;
        kal_uintptr size = 0;
        const int e = kal_task_stack(&base, &size);
        observe(kind::behaviour, e == kal_ok,
                "the calling context's stack bounds are reported");
        if (e == kal_ok) {
            observe(kind::behaviour, holds(at, e, base, size),
                    "the reported stack contains the calling context");
            // A stack that moved while its context ran would answer a question
            // about a region that is no longer this context's, and clause 7.2
            // makes the answer a fact about where the caller stands.
            void* base_again = nullptr;
            kal_uintptr size_again = 0;
            const int e_again = kal_task_stack(&base_again, &size_again);
            observe(kind::behaviour,
                    e_again == kal_ok && base_again == base && size_again == size
                        && holds(at, e_again, base_again, size_again),
                    "the same stack is reported for as long as the context runs");
        } else {
            unobserved(kind::behaviour, "the reported stack contains the calling context",
                       "the enquiry did not answer");
        }

        // The same question from a context the implementation did not start on,
        // which is the case an implementation is likeliest to answer with the
        // starter's region.
        kal_task t{};
        if (kal_task_start(asks_about_itself, nullptr, &t) == kal_ok) {
            kal_task_join(t);
            observe(kind::behaviour, load_acquire(&g_self_holds) == 1,
                    "a started context's stack bounds contain that context");
            observe(kind::behaviour, load_acquire(&g_self_stable) == 1,
                    "a started context is told the same stack each time it asks");
        } else {
            unobserved(kind::behaviour, "a started context's stack bounds contain that context",
                       "a context could not be started");
        }

        // A LEAST SIZE, version 0.16. A request the environment cannot meet is
        // reported as exhaustion, which is an answer and not a defect, so it is
        // recorded as not observed rather than as a failure.
        kal_task sized{};
        const int es = kal_task_start_sized(asks_for_room, nullptr, kSizedAsk, &sized);
        if (es == kal_ok) {
            kal_task_join(sized);
            observe(kind::behaviour, load_acquire(&g_sized_holds) == 1,
                    "a context started with a least stack size is told at least that size");
            observe(kind::behaviour, load_acquire(&g_sized_room) == 1,
                    "a context started with a least stack size has that room");
        } else if (es == kal_err_no_memory) {
            unobserved(kind::behaviour,
                       "a context started with a least stack size is told at least that size",
                       "the environment cannot provide a stack of four mebibytes");
        } else {
            observe(kind::behaviour, false,
                    "a least stack size is met or reported as exhaustion");
        }
        kal_task plain{};
        if (kal_task_start_sized(does_nothing, nullptr, 0, &plain) == kal_ok) {
            observe(kind::behaviour, kal_task_join(plain) == kal_ok,
                    "a least stack size of zero starts a context as kal_task_start does");
        } else {
            observe(kind::behaviour, false,
                    "a least stack size of zero starts a context as kal_task_start does");
        }
    }

    // The construction the interface exists to support. The count is exact:
    // an increment lost to a race is what an unsound mutex produces, and the
    // sum is the only thing that shows it.
    {
        kal_task t[kContexts]{};
        int started = 0;
        g_counter = 0;
        for (int i = 0; i < kContexts; ++i)
            if (kal_task_start(increment, nullptr, &t[i]) == kal_ok) ++started;
        for (int i = 0; i < started; ++i) kal_task_join(t[i]);
        observe(kind::behaviour, started == kContexts,
                "four execution contexts start");
        observe(kind::behaviour, g_counter == static_cast<long long>(started) * kIncrements,
                "a mutex built from the suspension primitive loses no increment");
        put("  increments: "); put_signed(g_counter);
        put(" of "); put_signed(static_cast<long long>(started) * kIncrements); put("\n");
    }

    // The identities of contexts that ran at the same time, compared with each
    // other. Comparing each with the starting context's is satisfied by an
    // implementation that answers one wrong value for all of them.
    {
        kal_task t[kIdentities]{};
        int started = 0;
        g_next_identity = 0;
        for (int i = 0; i < kIdentities; ++i) g_identities[i] = 0;
        for (int i = 0; i < kIdentities; ++i)
            if (kal_task_start(records_its_identity, nullptr, &t[i]) == kal_ok) ++started;
        for (int i = 0; i < started; ++i) kal_task_join(t[i]);

        bool distinct = started == kIdentities;
        for (int i = 0; i < started; ++i) {
            if (g_identities[i] == 0) distinct = false;
            for (int k = i + 1; k < started; ++k)
                if (g_identities[i] == g_identities[k]) distinct = false;
        }
        observe(kind::behaviour, distinct,
                "contexts that ran at the same time have identities distinct from each other");
    }

    // Relinquishing the processor is permitted to do nothing, and an
    // implementation without a scheduler returns immediately --- which is a
    // supply and not a simulation, so the observation is that it returns.
    { kal_task_yield(); observe(kind::behaviour, true, "relinquishing the processor returns"); }

    // A property that is claimed is a property that can be checked.
    if (kal::task::has(kal::task::wait_timeout)) {
        volatile kal_u32 never = 0;
        const kal_duration t0 = kal_time_monotonic();
        const int e = kal_task_wait(const_cast<const kal_u32*>(&never), 0u,
                                    30u * 1000u * 1000u);
        const kal_duration elapsed = kal_time_monotonic() - t0;
        observe(kind::behaviour, e == kal_err_again,
                "a wait with a timeout reports that it elapsed when nothing woke it");
        observe(kind::behaviour, elapsed >= 20u * 1000u * 1000u,
                "the wait lasted approximately the timeout it was given");
    } else {
        unobserved(kind::behaviour, "a wait honours a timeout",
                   "the implementation does not claim prop_wait_timeout");
    }

    if (kal::task::has(kal::task::thread_local_storage)) {
        g_per_context = 3;
        kal_task t{};
        if (kal_task_start(records_its_own, nullptr, &t) == kal_ok) {
            kal_task_join(t);
            observe(kind::behaviour,
                    load_acquire(&g_saw) == 7 && g_per_context == 3,
                    "a started context observes its own thread-local storage");
        } else {
            unobserved(kind::behaviour, "a started context observes its own thread-local storage",
                       "a context could not be started");
        }
    } else {
        unobserved(kind::behaviour, "a started context observes its own thread-local storage",
                   "the implementation does not claim prop_thread_local");
    }

    if (performs(kind::abi)) {
        observe(kind::abi, sizeof(kal_task) == sizeof(kal_uintptr),
                "a task handle occupies one machine word");
        const kal_uintptr assigned = (kal::task::preemptive | kal::task::parallel
                                    | kal::task::wait_timeout
                                    | kal::task::thread_local_storage
                                    | kal::task::priority).bits;
        observe(kind::abi, (kal_props(kal::macros::KAL_IFACE_TASK_M) & ~assigned) == 0,
                "the capability word contains no position the specification has not assigned");
        // ZERO IS `CANNOT SAY' AND IS DISTINCT FROM ONE, which is the whole
        // reason this enquiry exists: before it, a C library above answered 1
        // with no error and a program sizing a pool of workers got one worker.
        // An implementation that will not say must say so, and not say "one".
        const kal_uintptr n = kal_task_parallelism();
        observe(kind::behaviour,
                (kal_props(kal::macros::KAL_IFACE_TASK_M) & kal::task::parallel.bits) == 0 ? n == 1 : true,
                "an implementation whose contexts do not run at once reports one");
        observe(kind::behaviour, kal_task_parallelism() == n,
                "how many contexts can run at once is the same answer each time");
        // PHYSICAL CORES (0.19): zero is "cannot say", and a number said is
        // never more than the contexts that can run at once.
        const kal_uintptr cores = kal_task_cores();
        claim("kal_task_cores()", cores);
        observe(kind::behaviour, n == 0 || cores <= n,
                "the cores are no more than the contexts that can run at once");
        observe(kind::behaviour, kal_task_cores() == cores, "the cores are the same answer each time");

        // A CONTEXT'S CLAIM (0.19), lowered in a started context so that this
        // one keeps its own: an implementation that claims the property lowers
        // it, may refuse the raising (kal_err_permission), and refuses a claim
        // the specification does not name; one that does not, says so.
        {
            kal_task t{};
            if (kal_task_start(sets_its_priority, nullptr, &t) == kal_ok) {
                kal_task_join(t);
                if ((kal_props(kal::macros::KAL_IFACE_TASK_M) & kal::task::priority.bits) != 0) {
                    observe(kind::behaviour, g_priority[0] == kal_ok, "a context lowers its claim to background");
                    observe(kind::behaviour, g_priority[1] == kal_ok || g_priority[1] == kal_err_permission,
                            "it asks for low, and is granted it or refused with kal_err_permission");
                    observe(kind::behaviour, g_priority[2] == kal_ok || g_priority[2] == kal_err_permission,
                            "it asks for the default again, and is granted it or refused with kal_err_permission");
                    observe(kind::behaviour, g_priority[3] == kal_err_invalid, "a claim the specification does not name is refused");
                } else {
                    observe(kind::behaviour, g_priority[0] == kal_err_not_supported,
                            "an implementation without the property answers kal_err_not_supported");
                }
            } else {
                unobserved(kind::behaviour, "a context's claim on the processors", "a context could not be started");
            }
        }

        observe(kind::abi, kal_task_current() == kal_task_current(),
                "the identity of the calling context is stable within it");

        // A wake of no contexts is permitted and shall report that it woke
        // none, which is what a caller uses to decide whether to try again.
        volatile kal_u32 nobody = 0;
        kal_uintptr woken = 99;
        observe(kind::abi,
                kal_task_wake(const_cast<const kal_u32*>(&nobody), 0, &woken) == kal_ok
                    && woken == 0,
                "waking no contexts succeeds and reports that none were woken");
    }

    if (performs(kind::stability)) {
        // Starting and awaiting many contexts. An implementation that leaked a
        // stack or a handle per context stops here and nowhere earlier.
        bool all = true;
        const int rounds = repetitions / 10;
        for (int i = 0; i < rounds && all; ++i) {
            kal_task t{};
            if (kal_task_start(does_nothing, nullptr, &t) != kal_ok) all = false;
            else if (kal_task_join(t) != kal_ok) all = false;
        }
        observe(kind::stability, all, "contexts started and awaited many times keep starting");
        put("  contexts started and awaited: "); put_signed(rounds); put("\n");
    }

    if (performs(kind::cost)) {
        const int rounds = cost_iterations / 10;
        const kal_duration t0 = kal_time_monotonic();
        for (int i = 0; i < rounds; ++i) {
            kal_task t{};
            if (kal_task_start(does_nothing, nullptr, &t) == kal_ok) kal_task_join(t);
        }
        measure("starting and awaiting an execution context", kal_time_monotonic() - t0, rounds);

        volatile kal_u32 w = 0;
        const kal_duration t1 = kal_time_monotonic();
        for (int i = 0; i < cost_iterations; ++i) {
            kal_uintptr woken = 0;
            kal_task_wake(const_cast<const kal_u32*>(&w), 1, &woken);
        }
        measure("waking an address nothing waits upon", kal_time_monotonic() - t1, cost_iterations);
    }
#endif
}

}  // namespace okc::task
