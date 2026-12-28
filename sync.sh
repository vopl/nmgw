#!/bin/bash
# Delivery of nmgw to a Linux machine: rendezvous, gate-cli, ctrl.sh and the runtime libraries they need.
#   outAndroid                  apk -> nmgw@${RENDEZVOUS_HOST}:/home/nmgw/binaries/<date>
#   pack   [DIR]                build the kit with SHA256SUMS where the build ran (builder)
#   push                        pack + rsync the kit to the machine + check it there
#   check  DIR                  on the machine: SHA256SUMS and ldd without "not found"
#   install [ROOT [DIR]]        on the machine: kit -> ROOT/bin via a temporary name and rename; the previous
#                               ROOT/bin is kept as ROOT/bin-old-<date>; services are not touched, restart them
#                               with ROOT/bin/ctrl.sh
# The kit directory defaults to <repo>/../nmgw-stage-<YYYYMMDD>. Environment:
#   NMGW_TOOLCHAIN    where the build took Qt, OpenSSL and libstdc++ from
#   NMGW_SYSTEM_LIBS  sonames the machine takes from its own system instead of the kit
#   NMGW_DEPLOY_DEST  user@host:dir on the machine, the kit goes to dir/nmgw-stage-<YYYYMMDD>
#   NMGW_DEPLOY_PORT  ssh port of the machine
# The kit is a fixed set: anything else lying in bin/ (other executables, debug files, link scripts)
# is never delivered. Certificates and keys of nmgw-etc are not delivered either.
set -e

if [[ "$#" -lt 1 || "$#" -gt 3 ]]; then
  echo "usage: $0 outAndroid|pack [DIR]|push|check DIR|install [ROOT [DIR]]" >&2
  exit 1
fi

toolchain=${NMGW_TOOLCHAIN:-/home/builder/dci-be}
system_libs=${NMGW_SYSTEM_LIBS:-"libglib-2.0.so.0 libzstd.so.1"}
port=${NMGW_DEPLOY_PORT:-22}
binaries="rendezvous gate-cli"
[ -f "$0" ] && repo=$(cd "$(dirname "$(readlink -f "$0")")" && pwd)

die()
{
    echo "ERROR: $*" >&2
    exit 1
}

# sonames the file links to
needed_of()
{
    objdump -p "$1" 2>/dev/null | awk '$1=="NEEDED"{print $2}'
}

# Transitive closure of NEEDED of the binaries over the toolchain, as "soname=file" in got[]:
#   a file of the toolchain not listed for the machine system -> taken, its NEEDED is followed
#   listed for the machine system (system) -> skipped, not followed
#   absent from the toolchain (base): glibc of the build host, too old for the machine -> skipped, not followed
collect_libs()
{
    local queue=() so file
    declare -g -A got=()
    for b in $binaries; do
        for so in $(needed_of "$repo/bin/$b"); do queue+=("$so"); done
    done
    while [ ${#queue[@]} -gt 0 ]; do
        so=${queue[0]}; queue=("${queue[@]:1}")
        [ -n "${got[$so]:-}" ] && continue
        got[$so]=base
        for file in "$toolchain/lib64/$so" "$toolchain/lib/$so"; do
            if [ -e "$file" ]; then
                file=$(readlink -f "$file")
                got[$so]=system
                case " $system_libs " in
                    *" $so "*) ;;
                    *) got[$so]=$file
                       for dep in $(needed_of "$file"); do queue+=("$dep"); done;;
                esac
                break
            fi
        done
    done
}

# the kit is complete when both executables resolve every dependency by the kit and the base system
check_kit()
{
    ( cd "$1" && sha256sum -c SHA256SUMS --quiet ) || die "SHA256SUMS mismatch in $1"
    for b in $binaries; do
        n=$(LD_LIBRARY_PATH="$1/bin" ldd "$1/bin/$b" 2>&1 | grep -c 'not found' || true)
        [ "$n" = 0 ] || die "ldd $1/bin/$b: $n dependencies not found"
    done
    echo "kit $1: sha256 ok ($(wc -l < "$1/SHA256SUMS") files), ldd ok"
}

do_pack()
{
    local stage=${1:-$repo/../nmgw-stage-$(date +%Y%m%d)} so name
    for b in $binaries ctrl.sh; do
        [ -f "$repo/bin/$b" ] || die "$repo/bin/$b is missing, build first"
    done
    [ -d "$toolchain" ] || die "toolchain $toolchain not found, set NMGW_TOOLCHAIN"
    mkdir -p "$stage"
    rm -rf "$stage/bin" "$stage/SHA256SUMS"
    mkdir -p "$stage/bin"
    collect_libs
    [ ${#got[@]} -gt 0 ] || die "no NEEDED entries found in $repo/bin/$binaries"
    for so in $(printf '%s\n' "${!got[@]}" | LC_ALL=C sort); do
        case ${got[$so]} in
            system) echo "from the machine system: $so"; continue;;
            base) echo "from the base system: $so"; continue;;
        esac
        name=$(basename "${got[$so]}")
        cp -Lp "${got[$so]}" "$stage/bin/$name"
        [ "$name" = "$so" ] || ln -sfn "$name" "$stage/bin/$so"
        echo "kit: $so -> $name"
    done
    cp -p "$repo/bin/rendezvous" "$repo/bin/gate-cli" "$repo/bin/ctrl.sh" "$stage/bin/"
    ( cd "$stage" && find bin -type f | LC_ALL=C sort | xargs sha256sum > SHA256SUMS )
    check_kit "$stage"
}

do_push()
{
    local dest=${NMGW_DEPLOY_DEST:-hunky@$(tr -d '[:space:]' < "$repo/../nmgw-etc/rendezvousHost"):/home/hunky/nmgw}
    local stage=${1:-$repo/../nmgw-stage-$(date +%Y%m%d)} name dir
    do_pack "$stage"
    name=$(basename "$stage"); dir=${dest#*:}/$name
    rsync -a --delete -e "ssh -p $port" "$stage/" "$dest/$name/"
    ssh -p "$port" "${dest%%:*}" "bash -s check '$dir'" < "$0"
    echo "next on the machine: $dir, then install from it and restart with ctrl.sh"
}

do_install()
{
    local root=${1:-/home/hunky/nmgw} stage=${2:-$root/nmgw-stage-$(date +%Y%m%d)} old name link
    [ -d "$stage" ] || die "kit directory $stage not found"
    stage=$(readlink -f "$stage")
    check_kit "$stage"
    old=$root/bin-old-$(date +%Y%m%d)
    if [ ! -d "$old" ]; then
        cp -a "$root/bin" "$old" || die "backup to $old failed"
        echo "backup: $old"
    fi
    local links=$(cd "$stage" && find bin -type l | LC_ALL=C sort)
    while read -r sha path; do
        [ -f "$stage/$path" ] || continue
        name=$(basename "$path")
        cp -p "$stage/$path" "$root/.kit-$name" && mv -Tf "$root/.kit-$name" "$root/$path" || die "install $path failed"
    done < "$stage/SHA256SUMS"
    for link in $links; do
        ln -sfn "$(readlink "$stage/$link")" "$root/.kit-link" && mv -Tf "$root/.kit-link" "$root/$link" || die "install $link failed"
    done
    ( cd "$root" && sha256sum -c "$stage/SHA256SUMS" --quiet ) || die "installed files differ from the kit in $root"
    for link in $links; do
        [ -e "$root/$link" ] || die "$link is broken in $root"
    done
    echo "installed into $root/bin ($(wc -l < "$stage/SHA256SUMS") files); services not restarted"
    echo "restart: $root/bin/ctrl.sh restart rendezvous, then $root/bin/ctrl.sh restart gate-cli"
}

if [[ "$1" == "outAndroid" && "$#" -eq 1 ]]; then
    opts="-avr -ztu -h --info=progress2 -e 'ssh -p ${RENDEZVOUS_PORT_SSH}'"
    cmd="ssh -p ${RENDEZVOUS_PORT_SSH} nmgw@${RENDEZVOUS_HOST} mkdir -p /home/nmgw/binaries/$(date +%4Y-%m-%d)"
    echo sync local to remote: $cmd
    sh -c "$cmd"

    cmd="rsync $opts ./bin/{entry,gate}.apk nmgw@${RENDEZVOUS_HOST}:/home/nmgw/binaries/$(date +%4Y-%m-%d)/bin/"
    echo sync local to remote: $cmd
    sh -c "$cmd"
    exit 0
fi

case $1 in
    "pack")    do_pack "$2";;
    "push")    do_push "$2";;
    "check")   [ -n "$2" ] || die "kit directory required"; check_kit "$2";;
    "install") do_install "$2" "$3";;
    *) echo "unrecognized arg: $1" >&2; exit 1;;
esac
