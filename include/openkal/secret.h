/* openkal.secret --- a secret the environment keeps for the user the program
 * runs as. Version 0.26.2 (clause 11, entry 67).
 *
 * A PROGRAM THAT HOLDS A CREDENTIAL HAS NO RIGHT PLACE FOR IT WITHOUT THIS. A
 * file is read by whoever reads the disk --- a backup, a synchronised
 * directory, a configuration pasted into a report --- and clause 11 entry 6
 * leaves a program no mode to set on it. Encrypting the file needs a key, and a
 * key kept beside the file protects nothing from a reader of both. Every hosted
 * system this specification targets keeps such secrets for its user, encrypted
 * at rest and released to the user's session: a keychain, a credential manager,
 * a secret service. This interface is that facility and nothing more of it.
 *
 * THE STORE IS THE USER'S, AND A SECRET IN IT IS THE USER'S, NOT THE PROGRAM'S.
 * A secret one program puts is read by another program of the same user, and by
 * a later version of the same program, through the same implementation. One
 * system binds what a program stores to the code of that program, and a program
 * no vendor has signed is a different program after every build; the loader of
 * an image is such a program, and it is updated apart from the images it runs.
 * Measured: a secret stored by one build was refused to the next, even with an
 * access list naming no program. An implementation therefore does not bind a
 * secret to the program that stored it. What the store protects a secret from
 * is another user of the machine and a reader of the disk; it does not protect
 * it from another program the same user runs, which is the line clause 11
 * entry 6 draws for files and draws here for the same reason.
 *
 * NO OPERATION WAITS FOR A PERSON. A store may be locked, may have nowhere yet
 * to keep a secret, or may want the user to confirm a program's access. An
 * operation that would need someone to answer reports kal_err_again and changes
 * nothing; it shows nobody a question. An implementation that cannot tell
 * whether its environment is asking one --- a service that has not answered
 * yet --- bounds its wait and reports kal_err_again when the bound passes, and
 * whether the store changed is then not known. kal_err_again is "the operation
 * would block", which is what waiting for a person is (`openkal.timeout' reports
 * an expiry the same way). A program that can ask a person tells them what to
 * do and calls again; one that cannot keeps the secret somewhere else.
 *
 * WHY A STORE IS OPENED. Whether there is a store is a fact of the user's
 * session at the moment it is asked --- a desktop session has one, a remote
 * shell or a service may have none --- and it is a different fact from whether
 * a secret is in it. kal_secret_open reports the first (kal_err_not_found: the
 * environment keeps no store for this user now) and kal_secret_get the second
 * (kal_err_not_found: no secret under this name), so a caller never tells the
 * two apart by guessing. The store is a resource, as a directory is; its absence
 * is not the interface's absence, which clause 6.1 reports at the link and
 * clause 12.4 at load.
 *
 * A NAME HAS TWO PARTS, as each system's store names a secret: the service ---
 * the program or the site the secret is for --- and the account. Each part is
 * UTF-8 text of 1 to KAL_SECRET_NAME_MAX bytes with no control character
 * (U+0000 to U+001F, U+007F); another part is kal_err_invalid. An environment
 * that identifies a secret by one string makes it from the two, and an
 * operation never reaches the secret of another pair of names.
 *
 * AN IMPLEMENTATION KEEPS NO COPY. What it held of a secret while an operation
 * ran --- a message to a service, a child's output --- it overwrites before the
 * operation returns.
 */
#ifndef OPENKAL_SECRET_H
#define OPENKAL_SECRET_H
#include "types.h"
/* For kal_close, which releases a store (version 0.27). */
#include "stream.h"

/* The longest part of a name, in bytes. */
#define KAL_SECRET_NAME_MAX     255u

/* The length of secret every implementation keeps, whatever its bytes and its
 * names. A longer one an implementation may keep or refuse (kal_err_no_space):
 * one system keeps 2560 bytes and no more, and on another a secret reaches the
 * store through a tool that reads a command of 4094 bytes, which holds 1517
 * bytes of any secret beside the longest names. A token, a password or a key a
 * program holds is a fraction of this. */
#define KAL_SECRET_MIN_CAPACITY 1024u

/* A store, opened. */
struct kal_secret_store { kal_uintptr h; };

#ifdef __cplusplus
extern "C" {
#endif

/* Opens the store the environment keeps for the user the program runs as.
 *
 *   kal_err_not_found    the environment keeps no store for this user now: no
 *                        service answers, or the session keeps nothing beyond
 *                        itself
 *   kal_err_again        the store is there and cannot be used without a person
 *                        now: it is locked, has nowhere yet to keep a secret,
 *                        or did not answer within the bound
 *   kal_err_permission   the environment refuses this program the store
 *
 * A store that keeps secrets only until the session ends is not one this
 * interface opens: a secret put is one the program expects to read in a later
 * session. */
int  kal_secret_open (struct kal_secret_store* out);
/* The store is released with kal_close (KAL_KIND_SECRET). Version 0.27. */

/* Keeps `len' bytes at `secret' under the name, replacing what the name had.
 * The bytes are not interpreted; `len' may be zero.
 *
 *   kal_err_no_space   the store keeps no secret this long
 *   kal_err_exists     the environment identifies a secret by one string made
 *                      of the two parts, and that string names the secret of
 *                      another pair of names; nothing is replaced
 *   kal_err_again      a person would have to answer (above)
 *   kal_err_permission the store refuses this program */
int kal_secret_put(struct kal_secret_store, const char* service, kal_uintptr service_len,
                   const char* account, kal_uintptr account_len,
                   const void* secret, kal_uintptr len);

/* The secret kept under the name, in the shape every counting operation has
 * (env.h): min(cap, length) bytes written at `out', the length returned. A
 * caller that puts no secret longer than KAL_SECRET_MIN_CAPACITY reads each of
 * its own in one call with a buffer of that size; one that passes a capacity of
 * zero learns whether the name has a secret without receiving it.
 *
 *   kal_err_not_found  the name has no secret
 *   kal_err_again      a person would have to answer (above)
 *   kal_err_permission the store refuses this program */
kal_intptr kal_secret_get(struct kal_secret_store, const char* service, kal_uintptr service_len,
                          const char* account, kal_uintptr account_len,
                          void* out, kal_uintptr cap);

/* Removes the secret kept under the name.
 *
 *   kal_err_not_found  the name has no secret
 *   kal_err_again      a person would have to answer (above)
 *   kal_err_permission the store refuses this program */
int kal_secret_remove(struct kal_secret_store, const char* service, kal_uintptr service_len,
                      const char* account, kal_uintptr account_len);

#ifdef __cplusplus
}
#endif
#endif /* OPENKAL_SECRET_H */
