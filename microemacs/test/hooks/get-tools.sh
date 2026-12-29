#!/bin/bash
# Downloads the tools used by run.sh tools to ~/hooktools, or the directory HOOKTOOLS is set to, see README.md
#   test/hooks/get-tools.sh [tool ...]
# With no tools all are fetched. Any which are already there at the right version are left alone.
# Nothing is installed on the system. For Linux on x64 and macOS, needs curl, python3 and xz (Linux).
#
# To update one change its version and checksums, which are those published with the release.

all="go dotnet rust node less kotlin pwsh sass typst hadolint yamllint ruby"
top=${HOOKTOOLS:-$HOME/hooktools}

case "$(uname -s)-$(uname -m)" in
    Linux-x86_64)  os=linux ;;
    Darwin-arm64)  os=macarm ;;
    Darwin-x86_64) os=macx64 ;;
    *) echo "no tools for $(uname -s) $(uname -m)" >&2; exit 2 ;;
esac
# the value for this system
pick() { case $os in linux) echo "$1" ;; macarm) echo "$2" ;; macx64) echo "$3" ;; esac; }

die() { echo "   FAIL $tool: $*" >&2; exit 1; }

# fetch <file> <url> <sha256 or sha512>
fetch() {
    curl -fL --retry 2 -sS -o "$1" "$2" || die "could not download $2"
    local sum=256
    [ ${#3} -eq 128 ] && sum=512
    if command -v sha${sum}sum > /dev/null; then sum=$(sha${sum}sum "$1"); else sum=$(shasum -a $sum "$1"); fi
    [ "${sum%% *}" = "$3" ] || die "wrong checksum for $2"
}
unzip_to() { python3 -I -m zipfile -e "$1" "$2" || die "could not unpack $1"; }
untar() { tar xf "$@" || die "could not unpack $1"; }

# program <name> <command>: create bin/<name>, $d in the command is the top directory
program() {
    printf '#!/bin/sh\nd=$(cd "$(dirname "$0")/.." && pwd)\n%s "$@"\n' "$2" > "$top/bin/$1"
    chmod +x "$top/bin/$1"
}
github=https://github.com

# Each of these is run in an empty directory and leaves the tool in new/

get_go() {
    fetch t.tgz "https://go.dev/dl/go$version.$(pick linux-amd64 darwin-arm64 darwin-amd64).tar.gz" "$(pick \
        174b28eaedab04ef98bf14ee72d24122d14f66fcde618c76028b61d9f88fff91 \
        fc3e42ad253316ca380b8c79650e5949a2070035240bcba14020400eef19d2b0 \
        830cfc7aa9cac957f03908131bee2a0e0e5d5b22f1596e2b5dcdd8740e1ee597)"
    untar t.tgz
    mv go new
}
get_dotnet() {
    fetch t.tgz "https://builds.dotnet.microsoft.com/dotnet/Sdk/$version/dotnet-sdk-$version-$(pick linux-x64 osx-arm64 osx-x64).tar.gz" "$(pick \
        04194d97c08e371b9a91fa0617ad23dc6b228d3f7c776201c01af1433d569f95f3f30c88c6617c3bbc70f54eb8b4c4333a8b02bdb3ec80fb684dce54e2a37da5 \
        4930fde3d05c805ea811953d18fdad639dc5b06d865a24a5cbfa19552ec136b5cd30795d73c9cac5df4ec7e3f8c9236df154d2edb3ee3adbee0156f674cf4543 \
        7bfabbb3225bf94932bbc22e2bd736b4198c4411845de25e0f20c890acc018d3748932e243110a378d328e4fef46869e484d74078b180fbf596f5ded22db77e5)"
    mkdir new
    untar t.tgz -C new
    # the first build downloads some packages, get them now as the tests run at the same time and would clash
    mkdir first
    echo 'System.Console.WriteLine("ok");' > first/first.cs
    (. "$top/env.sh"; export DOTNET_ROOT=$PWD/new; cd first && "$DOTNET_ROOT/dotnet" build -v q first.cs) > log 2>&1 ||
        die "$(tail -3 log)"
}
get_rust() {
    local target
    target=$(pick x86_64-unknown-linux-gnu aarch64-apple-darwin x86_64-apple-darwin)
    fetch t.txz "https://static.rust-lang.org/dist/rust-$version-$target.tar.xz" "$(pick \
        1ca5a637c974ee38f38baf6d2bc697d87dc9c221579982d00b44a179f67a8858 \
        c0fdffa51b000e7f7a4bb80d3d230a83cf2da4d7161793093d379fe8c1ec2a9e \
        279c17ca6467d205bac29a80c2fdb9d9bb70b72c8228fa81614700deae88c404)"
    untar t.txz
    "rust-$version-$target/install.sh" --prefix="$PWD/new" --components="rustc,cargo,rust-std-$target" \
        --disable-ldconfig > log 2>&1 || die "$(tail -3 log)"
}
get_node() {
    local name
    name=node-v$version-$(pick linux-x64 darwin-arm64 darwin-x64)
    fetch t.txz "https://nodejs.org/dist/v$version/$name.tar.xz" "$(pick \
        e18f625c59096773a08eabc889e41a9b44a265478ca3ad36441b66f8216dde17 \
        b44dda7ea8b483f634fc68905757ce3f75f20a52467d748a12dfc364eb605960 \
        9f749d88dc6e897408052afabe47634f9543b3f79a1e019324cbc8adba4c4862)"
    untar t.txz
    mv "$name" new
}
get_less() {
    [ -x "$top/node/bin/node" ] || die "needs node"
    mkdir new
    # npm checks the packages against the checksums of its registry
    (. "$top/env.sh"; npm install --prefix new --ignore-scripts --no-audit --no-fund "less@$version") > log 2>&1 || die "$(tail -3 log)"
    program lessc 'exec "$d/node/bin/node" "$d/less/node_modules/less/bin/lessc"'
}
get_kotlin() {
    fetch t.zip "$github/JetBrains/kotlin/releases/download/v$version/kotlin-compiler-$version.zip" \
        eed3e0c994d7588d27f74e80c5623a97118006d78ed2c5bb756af97903815a27
    unzip_to t.zip .
    mv kotlinc new
    chmod +x new/bin/*
    java -version > /dev/null 2>&1 || echo "   NOTE kotlin needs Java, which was not found"
}
get_pwsh() {
    fetch t.tgz "$github/PowerShell/PowerShell/releases/download/v$version/powershell-$version-$(pick linux-x64 osx-arm64 osx-x64).tar.gz" "$(pick \
        a65a8c81e51dbc4d4f492c737b0a0c635444107748bfb470b04819932dde79eb \
        3f52dfa9246041c054f5014f43662e0823c25ad4a0e61401c878ad15b7863e27 \
        d81d48109194f69b072c2bb518d6adabb5d9b5e7e29df81f1356ab426fb84d90)"
    mkdir new
    untar t.tgz -C new
    chmod +x new/pwsh
    program pwsh 'exec "$d/pwsh/pwsh"'
}
get_sass() {
    fetch t.tgz "$github/sass/dart-sass/releases/download/$version/dart-sass-$version-$(pick linux-x64 macos-arm64 macos-x64).tar.gz" "$(pick \
        984ea3cd59de90485452afba0676abcce7e7bc218c37257c81271fa7e34cd268 \
        5dc4ae203f8d7718ea2e8514d3e9a9d5432348c6a9f9d7d77675778cbd9183cc \
        7ba9e8dca718ad37e37fda2c61986950150341affa52f77f1af61b15409c7915)"
    untar t.tgz
    mv dart-sass new
    program sass 'exec "$d/sass/sass"'
}
get_typst() {
    local name
    name=typst-$(pick x86_64-unknown-linux-musl aarch64-apple-darwin x86_64-apple-darwin)
    fetch t.txz "$github/typst/typst/releases/download/v$version/$name.tar.xz" "$(pick \
        a6d077d0a95eed5a2eba715b2dae06be954f624ccbf85758a03f389ded33118c \
        48f62ed034aa3a7978309579ac6ca00045e2ef0da73114e8af27cfd8e74dc05a \
        7f9fdd9584866245de9a79e0add8f9236fae6f40a8a45e2c4771ccc14db4e0fa)"
    untar t.txz
    mv "$name" new
    program typst 'exec "$d/typst/typst"'
}
get_hadolint() {
    mkdir new
    fetch new/hadolint "$github/hadolint/hadolint/releases/download/v$version/hadolint-$(pick linux-x86_64 macos-arm64 macos-x86_64)" "$(pick \
        5b4c1223c8490760ac79cc6993233a265c6f939ebd76c6abe86b4780b4753c68 \
        0b79ded0a6621e0b5d2b03c793dfc7e3112ec6ec56e63505aa9ad16a5eb38bb1 \
        0c7465c4b661bf40d195cd673b9746db4c4dddb74f259ff6856af86453d135e6)"
    chmod +x new/hadolint
    program hadolint 'exec "$d/hadolint/hadolint"'
}
get_yamllint() {
    local pypi=https://files.pythonhosted.org/packages
    fetch a.whl $pypi/05/92/aed08e68de6e6a3d7c2328ce7388072cd6affc26e2917197430b646aed02/yamllint-1.38.0-py3-none-any.whl \
        fc394a5b3be980a4062607b8fdddc0843f4fa394152b6da21722f5d59013c220
    fetch b.whl $pypi/f1/d9/7fb5aa316bc299258e68c73ba3bddbc499654a07f151cba08f6153988714/pathspec-1.1.1-py3-none-any.whl \
        a00ce642f577bf7f473932318056212bc4f8bfdf53128c78bbd5af0b9b20b189
    # the source, as it also works without the part in C which depends on the version of Python
    fetch c.tgz $pypi/e8/84/61687654a726c5a28b92f74c70745ee9bf769167e0222135399fe183abbe/pyyaml-6.0.5.tar.gz \
        0a4ff1cc504d5eb9d6b29df2b701379809d9a98a6d30c09a0ae135feb9b3b5f4
    mkdir new
    unzip_to a.whl new
    unzip_to b.whl new
    untar c.tgz
    mv pyyaml-6.0.5/lib/yaml new/
    program yamllint 'PYTHONPATH=$d/yamllint exec python3 -m yamllint'
}
get_ruby() {
    local f
    # there are no official binaries
    if [ $os != linux ] || ! command -v apt-get > /dev/null || ! apt-cache show ruby$version > /dev/null 2>&1; then
        echo "   SKIP ruby: only fetched on a Debian with ruby$version, install it on the system instead"
        exit 3
    fi
    # apt checks the packages against the signed lists of the release
    apt-get download ruby$version libruby$version rubygems-integration libyaml-0-2 > log 2>&1 || die "$(tail -3 log)"
    mkdir new
    for f in *.deb; do dpkg -x "$f" new || die "could not unpack $f"; done
    program ruby 'l=$d/ruby/usr/lib a=$d/ruby/usr/lib/x86_64-linux-gnu
LD_LIBRARY_PATH=$a RUBYLIB=$l/ruby/vendor_ruby:$l/ruby/'$version'.0:$a/ruby/'$version'.0:$a/ruby/vendor_ruby/'$version'.0 \
    exec "$d/ruby/usr/bin/ruby'$version'"'
}
version_of() {
    case $1 in
        go) echo 1.27.5 ;;       dotnet) echo 10.0.405 ;;  rust) echo 1.101.0 ;;
        node) echo 24.24.0 ;;    less) echo 4.9.1 ;;       kotlin) echo 2.5.0 ;;
        pwsh) echo 7.7.1 ;;      sass) echo 2.3.0 ;;       typst) echo 0.15.1 ;;
        hadolint) echo 2.18.0 ;; yamllint) echo 1.38.0 ;;  ruby) echo 3.3 ;;
        *) return 1 ;;
    esac
}

for tool in "$@"; do
    version_of "$tool" > /dev/null || { echo "unknown tool: $tool, there are: $all" >&2; exit 2; }
done
# the tools are replaced, so never use a directory which was made for something else
if [ -d "$top" ] && [ -n "$(ls -A "$top")" ] && [ ! -f "$top/env.sh" ]; then
    echo "$top is not a hooktools directory" >&2
    exit 2
fi
mkdir -p "$top/bin" "$top/home" "$top/versions" || exit 2
top=$(cd "$top" && pwd)
cat > "$top/env.sh" <<'E'
# Created by test/hooks/get-tools.sh
# Puts the tools in this directory first in the PATH, with their settings and caches in home/
# so that nothing of the user's is used or changed. Source it from bash or zsh, the directory can be moved.
hooktools=$(cd "$(dirname "${BASH_SOURCE:-$0}")" && pwd)
export HOOKTOOLS=$hooktools HOME=$hooktools/home
export DOTNET_ROOT=$hooktools/dotnet DOTNET_CLI_HOME=$HOME DOTNET_CLI_TELEMETRY_OPTOUT=1 DOTNET_NOLOGO=1 \
       DOTNET_SKIP_FIRST_TIME_EXPERIENCE=1 DOTNET_GENERATE_ASPNET_CERTIFICATE=false MSBUILDDISABLENODEREUSE=1 \
       NUGET_PACKAGES=$HOME/nuget
export GOPATH=$HOME/go GOCACHE=$HOME/gocache GOTOOLCHAIN=local GOTELEMETRY=off GOPROXY=off
export CARGO_HOME=$HOME/cargo POWERSHELL_TELEMETRY_OPTOUT=1 POWERSHELL_UPDATECHECK=Off
export PATH=$hooktools/bin:$hooktools/dotnet:$hooktools/go/bin:$hooktools/rust/bin:$hooktools/node/bin:$hooktools/kotlin/bin:$PATH
E

work=$(mktemp -d "$top/dl.XXXXXX") || exit 2
trap 'rm -rf "$work"' EXIT
failed=0
for tool in ${@:-$all}; do
    version=$(version_of "$tool")
    if [ -d "$top/$tool" ] && [ "$(cat "$top/versions/$tool" 2> /dev/null)" = "$version" ]; then
        echo "   $tool $version is already there"
        continue
    fi
    echo "   $tool $version"
    mkdir "$work/$tool"
    # in a subshell so that one which fails does not stop the others, and the old one is only replaced when all is well
    (cd "$work/$tool" && "get_$tool")
    state=$?
    if [ $state -eq 0 ]; then
        rm -rf "${top:?}/$tool" && mv "$work/$tool/new" "$top/$tool" && echo "$version" > "$top/versions/$tool" || failed=1
    elif [ $state -ne 3 ]; then
        failed=1
    fi
    rm -rf "${work:?}/$tool"
done
[ $failed -eq 0 ] && echo "== done, in $top" || echo "== some tools could not be fetched"
exit $failed
