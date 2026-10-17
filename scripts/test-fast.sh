#!/usr/bin/env bash
# Fast, host-side regression suite. Does not build an ISO or launch QEMU.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
# Always identify the failing test, even when the freestanding binary is silent.
CURRENT_TEST="setup"
trap 'status=$?; echo "::error::Aurora fast test failed: ${CURRENT_TEST} (exit ${status})" >&2' ERR
run_host() {
  local name="$1"; shift
  CURRENT_TEST="$name"
  echo "::group::test $name"
  gcc -O2 -Wall -Wextra -ffunction-sections -fdata-sections -Wl,--gc-sections "$@" -o "build/test-$name"
  "build/test-$name"
  echo "::endgroup::"
}
run_32() {
  local name="$1"; shift
  echo "::group::test $name (i386)"
  gcc -m32 -O2 -ffunction-sections -fdata-sections -Wl,--gc-sections -Iinclude "$@" -o "build/test-$name"
  "build/test-$name"
  echo "::endgroup::"
}
run_host pmm-release -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast -Iinclude tests/pmm-release.c
run_host hexline -Iuserland/include tests/hexline.c
run_host terminal-scroll -Iinclude tests/terminal-scroll.c
run_host pager -Iuserland/include tests/pager.c
run_host history -Iuserland/include tests/history.c
run_host keydecode -Iinclude tests/keydecode.c
run_host mouse-decode -Werror -Iinclude tests/mouse-decode.c
run_host pointer-move -Werror -Iuserland/include tests/pointer-move.c
run_host desktop-click -Werror -Iuserland/include tests/desktop-click.c
run_host mouse-queue -Werror -Iinclude tests/mouse-queue.c
run_host ata-order -Iinclude tests/ata-order.c
run_host bootdisk -Wno-int-to-pointer-cast -Iinclude tests/bootdisk.c
run_host completion -Iuserland/include tests/completion.c
run_host lineedit -Iuserland/include tests/lineedit.c
run_host wait-arguments -Werror tests/wait-arguments.c
run_host exec-arguments -Werror tests/exec-arguments.c
run_host headlines -Iuserland/include tests/headlines.c
run_host taillines -Iuserland/include tests/taillines.c
run_host filecompare -Iuserland/include tests/filecompare.c
run_host filechecksum -Iuserland/include tests/filechecksum.c
run_host filecounts -Iuserland/include tests/filecounts.c
run_32 elf-validation tests/elf-validation.c
run_32 fat-cwd tests/fat-cwd.c
run_32 fat-paths tests/fat-paths.c
run_32 fat-copy tests/fat-copy.c
CURRENT_TEST="process-control (freestanding i386)"
echo "::group::test process-control (freestanding i386)"
gcc -m32 -O2 -ffreestanding -fno-pie -fno-stack-protector -ffunction-sections -fdata-sections -Iinclude -nostdlib -no-pie -Wl,--gc-sections -Wl,-e,_start tests/process-control.c -o build/test-process-control
build/test-process-control
echo "::endgroup::"
CURRENT_TEST="process-reap-isolated (freestanding i386)"
echo "::group::test process-reap-isolated (freestanding i386)"
gcc -m32 -O2 -ffreestanding -fno-pie -fno-stack-protector -ffunction-sections -fdata-sections -Iinclude -nostdlib -no-pie -Wl,--gc-sections -Wl,-e,_start tests/process-reap-isolated.c -o build/test-process-reap-isolated
build/test-process-reap-isolated
echo "::endgroup::"
CURRENT_TEST="process-capacity-isolated (freestanding i386)"
echo "::group::test process-capacity-isolated (freestanding i386)"
gcc -m32 -O2 -ffreestanding -fno-pie -fno-stack-protector -ffunction-sections -fdata-sections -Iinclude -nostdlib -no-pie -Wl,--gc-sections -Wl,-e,_start tests/process-capacity-isolated.c -o build/test-process-capacity-isolated
build/test-process-capacity-isolated
echo "::endgroup::"
CURRENT_TEST="user-permissions (freestanding i386)"
echo "::group::test user-permissions (freestanding i386)"
gcc -m32 -ffreestanding -fno-pie -fno-stack-protector -ffunction-sections -fdata-sections -Iinclude -nostdlib -no-pie -Wl,--gc-sections -Wl,-e,_start tests/user-permissions.c kernel/paging.c -o build/test-user-permissions
build/test-user-permissions
echo "::endgroup::"
echo "AURORA_FAST_TESTS_OK"
