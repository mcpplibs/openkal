#!/usr/bin/env bash
# Compares an implementation's exported C surface against SURFACE.txt.
#
# Clause 9 of the specification requires this comparison. It examines the
# artefact rather than the behaviour, so it is neither slow nor subject to
# incomplete coverage, and it detects the one freedom an implementation retains
# after the language has removed the others: the addition of names.
#
#   check-surface.sh [--complete] [--interfaces|--toml] [--migration <table>] <surface-list> <object>...
#
# Without --complete, an absent name denotes an interface the implementation
# does not provide, which clause 3 permits. With --complete, every name in the
# list is required, which is what an implementation claiming the whole
# specification asserts.
#
# --interfaces WRITES THE ANSWER THE COMPARISON ALREADY REACHES, AND THAT IS
# WHY IT IS A MODE OF THIS SCRIPT RATHER THAN A SECOND ONE. Clause 9's surface
# comparison walks SURFACE.txt group by group and decides, for each, whether
# the artefact exports it whole, in part, or not at all. "Which interfaces does
# this implementation provide" is that same walk, stopped one step earlier.
# Deriving it anywhere else would be the same decision written twice, and the
# copy would go stale the first time a group was added.
#
# --interfaces prints one interface name per line. --toml prints the array a
# manifest carries, so that a package's `[kernel-abi] provides-interfaces` is
# GENERATED FROM THE ARTEFACT rather than written by hand: a declaration
# derived from the thing it describes cannot disagree with it, and a package
# that gains an interface cannot forget to say so.
#
# --migration NAMES THE REPLACEMENT. Given a version's machine-readable table
# (docs/migration/<version>.toml), a name the specification no longer has is
# reported with what replaced it, so an implementation still exporting a name
# of the previous version is told what to export instead.
#
# A group exported in PART is a defect under --complete and is reported as
# such; under --interfaces it is simply not listed, because an interface is
# provided in whole or not at all (clause 3) and half of one is not a smaller
# claim but a different, false one.
set -euo pipefail

complete=0
emit=''
migration=''
while :; do
    case "${1:-}" in
        --complete)   complete=1; shift ;;
        --migration)  migration="${2:?--migration needs a table}"; shift 2 ;;
        --interfaces) emit=lines;  shift ;;
        --toml)       emit=toml;   shift ;;
        *) break ;;
    esac
done

list="${1:?usage: check-surface.sh [--complete] <surface-list> <object>...}"
shift
[ "$#" -gt 0 ] || { echo "no objects given" >&2; exit 2; }

spec="$(grep -vE '^[[:space:]]*(#|$)' "$list" | sort -u)"

# T and W are functions; R, D, B and S are data. All are exported and all are
# therefore part of the surface. A checker that inspected only text would report
# a conforming surface for an implementation that had added a capability word.
#
# A leading underscore is removed before comparison. Some systems prefix C
# symbols with one and some do not, and a checker that ignored the difference
# would find no names at all on one of them — and would report that as success,
# because an empty surface contains nothing unspecified. The defect was found by
# writing a second implementation, which is what a second implementation is for.
# THE SYMBOL READER IS NAMED, BECAUSE `nm` DOES NOT READ EVERY OBJECT THIS
# ECOSYSTEM PRODUCES.
#
# A wasm object is not an ELF, and the host's binutils `nm` reports
# "file format not recognized" for one. The reader that does read it ships with
# the toolchain that produced it -- `llvm-nm` inside the emsdk payload -- so it
# is named in the environment rather than assumed, in the same way the runner
# and the features are. The default is unchanged, so every existing caller is.
#
# This is the same class of defect as the leading-underscore note above, found
# the same way: by writing another implementation.
NM="${NM:-nm}"

found="$($NM --defined-only "$@" \
  | awk '$2=="T"||$2=="W"||$2=="R"||$2=="D"||$2=="B"||$2=="S"{print $3}' \
  | sed 's/^_//' \
  | grep '^kal_' | sort -u || true)"

# An empty surface is never a conforming one. Every implementation exports
# something, so nothing found means the objects were wrong or the symbols were
# not recognised, and reporting success would conceal both.
if [ -z "$found" ]; then
    echo "no exported name beginning with kal_ was found; the objects or the symbol format are wrong" >&2
    exit 1
fi

status=0
while read -r name; do
    [ -n "$name" ] || continue
    # A HERE-STRING AND NOT A PIPE, AND THE DIFFERENCE IS A FALSE RED.
    #
    # `grep -q' exits at the FIRST match, which closes the pipe under a `printf'
    # that may still be writing; the printf then dies of SIGPIPE, and `pipefail'
    # at the top of this file makes the whole pipeline report failure. The `!'
    # inverts that into "not in the specification" --- for a name that IS in it.
    #
    # It depends on whether the list fits in the pipe buffer before grep
    # exits, so it fires occasionally and passes on a re-run, which is the worst
    # shape a check can have: openkal-macos reported `kal_stdin' missing on one
    # run and clean on the next with no change between them. The name is the
    # twenty-seventh line of SURFACE.txt --- an early match is exactly the case
    # that leaves the most left to write.
    if ! grep -qxF -- "$name" <<< "$spec"; then
        replaced=''
        if [ -n "$migration" ]; then
            # The entry whose `old' list holds the name, and its `new'. An entry spans
            # the lines from one `[[' to the next.
            replaced="$(awk -v want="\"$name\"" '
                /^\[\[/ { if (hit && repl != "") { print repl; done = 1; exit } hit = 0; repl = ""; inold = 0 }
                /^old[[:space:]]*=/ { inold = 1 }
                /^(new|how|name)[[:space:]]*=/ { inold = 0 }
                inold && index($0, want) { hit = 1 }
                /^new[[:space:]]*=/ { repl = $0; sub(/^new[[:space:]]*=[[:space:]]*/, "", repl); gsub(/"/, "", repl) }
                END { if (!done && hit && repl != "") print repl }
            ' "$migration")"
        fi
        if [ -n "$replaced" ]; then
            echo "exported name is not in the specification: $name (replaced by $replaced)" >&2
        else
            echo "exported name is not in the specification: $name" >&2
        fi
        status=1
    fi
done <<< "$found"

# --complete, and what it means once the specification has an optional tier.
#
# It used to mean "every name in the list is exported", which is the claim of an
# implementation that provides the whole specification. That claim stopped being
# the right one the moment an interface became optional: an implementation that
# declines an optional interface is not incomplete, and clause 6.1 says so.
#
# So --complete is checked GROUP BY GROUP, which is the rule SURFACE.txt's own
# header already states --- "an implementation provides an interface in whole or
# not at all, so the absence of a group below denotes an interface the
# implementation does not provide and is not a deviation". A group none of whose
# names is exported is an interface not provided. A group SOME of whose names
# are exported is the thing this check exists to catch: half an interface.
# --interfaces / --toml: the same group walk, reporting which interfaces the
# artefact provides WHOLE. Written before the --complete block so that a caller
# asking for both gets the list and the verdict from one reading of the list.
if [ -n "$emit" ]; then
    provided=''
    group=''; want=''
    emit_group() {
        [ -n "$group" ] && [ -n "$want" ] || return 0
        # `openkal.version` is not an interface (SURFACE.txt says so in its own
        # header: it provides no resource). Every conforming implementation
        # exports it, so listing it would put a name in every package's
        # declaration that answers nothing.
        [ "$group" != "openkal.version" ] || return 0
        local present=0 absent=0
        while read -r name; do
            [ -n "$name" ] || continue
            if grep -qxF -- "$name" <<< "$found"; then present=$((present+1))
            else absent=$((absent+1)); fi
        done <<< "$want"
        if [ "$present" -gt 0 ] && [ "$absent" -eq 0 ]; then
            provided="$provided$group
"
        fi
    }
    while IFS= read -r line; do
        case "$line" in
            # The heading may carry prose after the name --- SURFACE.txt's
            # `openkal.version` row explains there why it is spelled as a group
            # and is not an interface --- so the name is the first word of it
            # and not the rest of the line.
            '# openkal.'*) emit_group; group="${line#\# }"; group="${group%% *}"; want='' ;;
            '#'*|'') ;;
            *) want="$want$line
" ;;
        esac
    done < "$list"
    emit_group
    if [ -z "$provided" ]; then
        echo "no interface is exported whole; refusing to write an empty declaration" >&2
        exit 1
    fi
    if [ "$emit" = toml ]; then
        echo "provides-interfaces = ["
        while read -r g; do [ -n "$g" ] && printf '    "%s",\n' "$g"; done <<< "$provided"
        echo "]"
    else
        printf '%s' "$provided"
    fi
    exit 0
fi

if [ "$complete" -eq 1 ]; then
    group=''; want=''
    check_group() {
        [ -n "$group" ] && [ -n "$want" ] || return 0
        local present=0 absent=0 missing=''
        while read -r name; do
            [ -n "$name" ] || continue
            # A here-string for the reason given above. Here the same SIGPIPE
            # would UNDER-COUNT what is exported, so a complete interface would
            # be reported as half of one.
            if grep -qxF -- "$name" <<< "$found"; then present=$((present+1))
            else absent=$((absent+1)); missing="$missing $name"; fi
        done <<< "$want"
        if [ "$present" -gt 0 ] && [ "$absent" -gt 0 ]; then
            echo "$group is provided in part: $absent of $((present+absent)) names are not exported --" >&2
            for m in $missing; do echo "    $m" >&2; done
            status=1
        fi
    }
    while IFS= read -r line; do
        case "$line" in
            '# openkal.'*) check_group; group="${line#\# }"; want='' ;;
            '#'*|'') ;;
            *) want="$want$line
" ;;
        esac
    done < "$list"
    check_group
fi

if [ "$status" -eq 0 ]; then
    n=$(printf '%s\n' "$found" | grep -c .)
    if [ "$complete" -eq 1 ]; then
        echo "exported surface is complete and conforms: $n name(s)"
    else
        echo "exported surface conforms: $n name(s)"
    fi
fi
exit "$status"
