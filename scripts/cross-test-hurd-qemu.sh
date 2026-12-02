#!/bin/bash
set -euo pipefail
export LC_ALL=C

if (( $# < 6 )); then
  printf 'Usage: bash %s ARCH KERNEL HURD-STAGE GLIBC-BUILD RUNTIME OUTPUT [SUBDIR/TEST ...]\n' \
    "$0" >&2
  exit 2
fi

arch=$1
kernel=$(realpath -e -- "$2")
stage=$(realpath -e -- "$3")
build=$(realpath -e -- "$4")
runtime=$(realpath -e -- "$5")
mkdir -p -- "$6"
output=$(realpath -e -- "$6")
shift 6
src=$(cd -- "$(dirname -- "$0")/.." && pwd)
jobs=${GLIBC_QEMU_JOBS:-2}
timeout=${GLIBC_QEMU_TIMEOUT:-180}
cpus=${GLIBC_QEMU_CPUS:-1}
mach_args=${GLIBC_QEMU_MACH_ARGS:-}
keep_artifacts=${GLIBC_QEMU_KEEP_ARTIFACTS:-0}
[[ $jobs =~ ^[1-9][0-9]*$ && $timeout =~ ^[1-9][0-9]*$ && $cpus =~ ^[1-9][0-9]*$ ]]
if [[ $keep_artifacts != 0 && $keep_artifacts != 1 ]]; then
  printf 'GLIBC_QEMU_KEEP_ARTIFACTS must be 0 or 1.\n' >&2
  exit 2
fi

memory=768M
console=(-display none -serial stdio)
case "$arch" in
  aarch64) machine=(-machine virt,gic-version=2 -cpu cortex-a53) ;;
  riscv64) machine=(-machine virt) ;;
  loongarch64) machine=(-machine virt -cpu la464) ;;
  mips64el)
    machine=(-machine malta -cpu MIPS64R2-generic)
    console=(-display none -serial null -serial null -serial stdio)
    memory=256M ;;
  *) printf 'Unsupported architecture: %s\n' "$arch" >&2; exit 2 ;;
esac
case "$arch" in
  aarch64|riscv64)
    device=(-global virtio-mmio.force-legacy=false -device virtio-blk-device,drive=root) ;;
  *) device=(-device virtio-blk-pci,disable-legacy=on,drive=root) ;;
esac

if (( $# == 0 )); then
  set -- htl/tst-barrier1 htl/tst-cancel1 htl/tst-cond1 htl/tst-join1 \
    htl/tst-key1 htl/tst-mutex1 htl/tst-once1 htl/tst-pt-tls1 htl/tst-rwlock1 htl/tst-sem1 \
    elf/tst-dlopen-self elf/tst-tls1 hurd/test-sig-xstate hurd/test-sig-rpc-interrupted \
    malloc/tst-calloc malloc/tst-malloc-thread-exit posix/tst-fork \
    posix/tst-hurd-waitid-nohang posix/tst-waitid signal/tst-hurd-signal-context \
    signal/tst-hurd-sigchld signal/tst-raise signal/tst-sigaction signal/tst-signal \
    string/tst-strlen string/tst-strtok_r
fi
declare -A targets=() selected=()
for test in "$@"; do
  if [[ ! $test =~ ^[a-zA-Z0-9_-]+/[a-zA-Z0-9_-]+$ || -n ${selected[$test]:-} ]]; then
    printf 'Expected a unique SUBDIR/TEST: %s\n' "$test" >&2
    exit 2
  fi
  selected[$test]=yes
  targets[${test%/*}]+="$build/$test "
done

loader=ld-$arch.so.1
if ! awk -v arch="$arch" '$1 == "config-machine" && $3 == arch { found=1 }
    END { exit !found }' "$build/config.make"; then
  printf 'Architecture does not match the configured build.\n' >&2
  exit 2
fi

work=$(mktemp -d "$output/glibc-$arch.XXXXXX")
qemu=
stop_qemu () {
  if [[ -n $qemu ]]; then
    kill "$qemu" 2>/dev/null || :
    wait "$qemu" 2>/dev/null || :
    qemu=
  fi
}
cleanup () {
  local status=$?
  stop_qemu
  if [[ $keep_artifacts == 0 ]]; then
    rm -rf -- "$work/root" "$work/modules" "$work/root.ext2" "$work/boot.cpio" || {
      printf 'Could not remove temporary guest artifacts from %s\n' "$work" >&2
      if (( status == 0 )); then status=1; fi
    }
  fi
  exit "$status"
}
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
printf 'Partial glibc QEMU run: %s\n' "$work"
{
  printf 'GLIBC_QEMU_JOBS=%q GLIBC_QEMU_TIMEOUT=%q GLIBC_QEMU_CPUS=%q GLIBC_QEMU_CC=%q' \
    "$jobs" "$timeout" "$cpus" "${GLIBC_QEMU_CC:-}"
  printf ' GLIBC_QEMU_MACH_ARGS=%q GLIBC_QEMU_KEEP_ARTIFACTS=%q' \
    "$mach_args" "$keep_artifacts"
  printf ' %q' bash "$src/scripts/cross-test-hurd-qemu.sh" \
    "$arch" "$kernel" "$stage" "$build" "$runtime" "$output" "$@"
  printf '\n'
} > "$work/reproduce.sh"
make_args=(-r -j"$jobs" "objdir=$build" run-built-tests=no)
if [[ -n ${GLIBC_QEMU_CC:-} ]]; then make_args+=("CC=$GLIBC_QEMU_CC"); fi
if ! (
  make -C "$src/support" "${make_args[@]}" hurd-qemu-test-runner=yes \
    "$build/support/hurd-qemu-test-runner" || exit
  for subdir in "${!targets[@]}"; do
    read -r -a programs <<< "${targets[$subdir]}"
    make -C "$src/$subdir" "${make_args[@]}" "${programs[@]}" || exit
  done
) > "$work/build.log" 2>&1; then
  tail -40 "$work/build.log" >&2
  exit 1
fi
if ! cmp -s "$build/elf/ld.so" "$runtime/lib/$loader" \
  || ! cmp -s "$build/libc.so" "$runtime/lib/libc.so.0.3" \
  || ! cmp -s "$build/hurd/libhurduser.so.0.3" "$runtime/lib/libhurduser.so.0.3"; then
  printf 'Staged loader, libc or libhurduser does not match the test build.\n' >&2
  exit 2
fi

root=$work/root
modules=$work/modules
mkdir -p "$root"/{dev/shm,glibc-tests,hurd,lib,libexec,servers,tmp} "$modules"
chmod 1777 "$root"/{dev/shm,tmp}
touch "$root/servers/"{startup,exec} "$root/glibc-tests/empty"
servers=(auth exec proc startup term)
if [[ -e $stage/hurd/pflocal || -L $stage/hurd/pflocal ||
      -e $stage/hurd/ifsock || -L $stage/hurd/ifsock ]]; then
  if [[ ! -x $stage/hurd/pflocal || ! -x $stage/hurd/ifsock ||
        ! -r $stage/lib/libpipe.so.0.3 ]]; then
    printf 'AF_UNIX fixture requires hurd/pflocal, hurd/ifsock and lib/libpipe.so.0.3 in HURD-STAGE.\n' >&2
    exit 2
  fi
  servers+=(pflocal ifsock)
  mkdir -p "$root/servers/socket"
  touch "$root/servers/socket/1"
fi
for server in "${servers[@]}"; do
  install "$stage/hurd/$server" "$root/hurd/"
done
install "$stage/libexec/console-run" "$root/libexec/"
install "$build/support/hurd-qemu-test-runner" "$root/libexec/runsystem"
shopt -s nullglob
for library in "$stage"/lib/*.so.* "$runtime"/{lib,usr/lib}/*.so.*; do
  install "$library" "$root/lib/"
done
install "$root/lib/$loader" "$modules/ld.so.1"
install "$stage/hurd/ext2fs.static" "$modules/ext2fs.static"
for test in "$@"; do
  install -D "$build/$test" "$root/glibc-tests/$test"
done
if [[ -n ${selected[htl/tst-cancel4]:-} ]]; then
  install -m 644 "$src/htl/Makefile" "$root/tmp/Makefile"
fi
printf '%s\n' "$@" > "$work/manifest"
install -m 644 "$work/manifest" "$root/glibc-tests/manifest"

image=$work/root.ext2
size=$(du -sm "$root" | cut -f1)
truncate -s "$((size + 24))M" "$image"
mke2fs -q -F -t ext2 -o hurd -I 128 -b 4096 \
  -O none,ext_attr,resize_inode,dir_index,sparse_super,large_file -d "$root" "$image"
{
  printf '/lib/%s %s\n' "$loader" '/hurd/exec $(exec-task=task-create)'
  printf '%s\n' '/hurd/ext2fs.static --multiboot-command-line=${kernel-command-line} --host-priv-port=${host-port} --device-master-port=${device-port} --exec-server-task=${exec-task} --kernel-task=${kernel-task} -T typed device:vd0 $(task-create) $(task-resume)'
} > "$modules/boot.script"
(
  cd "$modules"
  printf '%s\n' boot.script ld.so.1 ext2fs.static | cpio --quiet -o -H newc
) > "$work/boot.cpio"

log=$work/serial.log
: > "$log"
"qemu-system-$arch" "${machine[@]}" "${console[@]}" -smp "$cpus" -m "$memory" \
  -monitor none -no-reboot -kernel "$kernel" -append "-v${mach_args:+ $mach_args}" \
  -initrd "$work/boot.cpio" \
  -drive "if=none,id=root,format=raw,file=${image//,/,,}" "${device[@]}" \
  </dev/null > "$log" 2>&1 &
qemu=$!
deadline=$((SECONDS + timeout))
until grep -Fqx 'GLIBC-QEMU DONE' <(tr -d '\r' < "$log"); do
  if (( SECONDS >= deadline )) || ! kill -0 "$qemu" 2>/dev/null; then break; fi
  sleep 1
done
stop_qemu

tr -d '\r' < "$log" | awk -v expected_cpus="$cpus" '
  NR == FNR { names[++count] = $0; next }
  /^GLIBC-QEMU CPUS [1-9][0-9]*$/ {
    if (++cpu_reports != 1 || ready || done) invalid = 1
    online_cpus = $3 + 0
  }
  /^GLIBC-QEMU READY$/ { if (cpu_reports != 1) invalid = 1; ready++ }
  /^GLIBC-QEMU RUN / {
    if (ready != 1 || done || $3 != names[++started] || started != finished + 1)
      invalid = 1
  }
  /^GLIBC-QEMU (EXIT|SIGNAL) / {
    if ($3 != names[++finished] || started != finished || $4 !~ /^[0-9]+$/)
      invalid = 1
    else {
      status[$3] = $2 == "SIGNAL" ? "SIGNAL " $4 : $4 == 0 ? "PASS" : \
        $4 == 77 ? "UNSUPPORTED" : $4 == 126 ? "ERROR exec (126)" : "FAIL exit (" $4 ")"
    }
  }
  /^GLIBC-QEMU DONE$/ { if (finished != count) invalid = 1; done++ }
  END {
    for (index_ = 1; index_ <= count; index_++) {
      name = names[index_]
      result = name in status ? status[name] : index_ <= started ? "INCOMPLETE" : "NOTRUN"
      print result ": " name
      if (result != "PASS" && result != "UNSUPPORTED") failed = 1
    }
    if (invalid || cpu_reports != 1 || ready != 1 || done != 1)
      print "ERROR: guest did not produce a complete, ordered result stream"
    if (cpu_reports == 1) {
      print "Mach online CPUs: " online_cpus
      if (online_cpus != expected_cpus)
        printf "ERROR: requested %d CPUs but Mach brought %d online\n", expected_cpus, online_cpus
    }
    exit (failed || invalid || cpu_reports != 1 || ready != 1 || done != 1 ||
          online_cpus != expected_cpus)
  }' "$work/manifest" - | tee "$work/results.txt"
