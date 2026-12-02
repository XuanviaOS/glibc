#!/bin/bash
set -euo pipefail

if [[ $# != 4 ]]; then
  echo "Usage: $0 BUILD-DIR SSH-HOST EXPECTED-UNAME-M NEW-LOG" >&2
  exit 2
fi

source_dir=$(cd -- "$(dirname -- "$0")/.." && pwd -P)
build_dir=$(cd -- "$1" && pwd -P)
host=$2
machine=$3
log=$4
wrapper=$source_dir/scripts/cross-test-ssh.sh
ssh_command='ssh -o BatchMode=yes -o ConnectTimeout=10'
if [[ ! $source_dir =~ ^[a-zA-Z0-9_./+-]+$ || ! $build_dir =~ ^[a-zA-Z0-9_./+-]+$
      || ! $host =~ ^[a-zA-Z0-9][a-zA-Z0-9_.@-]*$ ]]; then
  echo 'Use shell-safe source and build paths and an SSH host alias.' >&2
  exit 2
fi
if ! grep -Fxq "srcdir = $source_dir" "$build_dir/Makefile"; then
  echo 'The build directory must be configured from this glibc source tree.' >&2
  exit 2
fi
if ! (set -o noclobber; : > "$log"); then
  exit 2
fi
log=$(realpath -- "$log")

cd -- "$build_dir"
exec > >(tee -a -- "$log") 2>&1

guest_run ()
{
  "$wrapper" --ssh "$ssh_command" "$host" "$@"
}

guest_identity=$(guest_run uname -s -m)
guest_uid=$(guest_run id -u)
if [[ $guest_identity != "GNU $machine" || ! $guest_uid =~ ^[1-9][0-9]*$ ]]; then
  printf 'Expected unprivileged GNU %s guest; got %s, UID %s.\n' \
    "$machine" "$guest_identity" "$guest_uid" >&2
  exit 1
fi
if [[ $guest_uid != "$EUID" ]]; then
  printf 'Guest UID %s must match the build user UID %s on the shared filesystem.\n' \
    "$guest_uid" "$EUID" >&2
  exit 1
fi

probe=$(mktemp -d "$build_dir/.hurd-check.XXXXXX")
trap 'rm -f -- "$probe/host" "$probe/guest" "$probe/started"; rmdir -- "$probe"' EXIT
if ! guest_run test -r "$source_dir/Makeconfig"; then
  echo "Guest cannot read the source at $source_dir." >&2
  exit 1
fi
printf '%s\n' "${probe##*/}" > "$probe/host"
if ! guest_run cp "$probe/host" "$probe/guest" \
    || ! cmp -s "$probe/host" "$probe/guest"; then
  echo "Guest cannot read and write shared build files at $build_dir." >&2
  exit 1
fi

touch -- "$probe/started"
status=0
make -j"${GLIBC_HURD_CHECK_JOBS:-4}" check run-built-tests=yes tests-summary=yes \
  "test-wrapper=$wrapper --ssh '$ssh_command' $host" || status=$?
if [[ ! -s tests.sum || ! tests.sum -nt $probe/started ]]; then
  echo 'No fresh tests.sum: the full suite did not finish.' >&2
  exit 1
fi
printf 'Test results: %s/tests.sum\n' "$build_dir"
exit "$status"
