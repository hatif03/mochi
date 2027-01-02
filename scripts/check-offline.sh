#!/bin/sh
# Fails if the code that hears you gains a way onto the network.
#
# The window, the talk key, recording, transcription and paste run in `mochi.run_app` (app/) and in
# the engine (engine/). Blood checks effects at compile time: a function can only call what its
# `needs { ... }` row holds, so a network call inside them does not build. This script fails if
# someone widens those rows to a network service, gives the engine a package dependency, or links a
# network library into the native code. Downloads (`mochi fetch`, `mochi helpers`, `mochi update`) are the
# only commands with `http.Client`. AI formatting (`mochi polish`, off by default) is the one other network
# step: a child process that runs the system curl, from app/polish.blood and nowhere else.
#
# usage: sh scripts/check-offline.sh   (after `blood check` in app/ and engine/)
set -eu
cd "$(dirname "$0")/.."
fail() { echo "check-offline: $*" >&2; exit 1; }
no_net() {
  case "$2" in
    *http.*|*Net*|*Socket*|*tls.*) fail "$1 can reach the network: $2" ;;
  esac
  echo "$2"
}
# Assigned first: `set -e` does not see a failure inside "$(...)" passed as an argument.
app_sig=$(cd app && blood show --sig mochi.run_app mochi.app_on) || fail "cannot read the app's signatures"
no_net "the app window" "$app_sig"
engine_sig=$(cd engine && blood show --sig ta.main ta.cmd_serve ta.cmd_stream) || fail "cannot read the engine's signatures"
no_net "the engine" "$engine_sig"
if grep -n "Dep {" engine/package.blood; then fail "the engine has a package dependency"; fi
if grep -nE "ws2_32|winhttp|wininet|WSAStartup|getaddrinfo|socket\(|NSURLSession|NSURLConnection|CFNetwork|curl_|URLRequest" \
  app/win_input.c app/mac_input.m app/linux_input.c engine/*.c engine/*.m app/package.blood engine/package.blood; then
  fail "native code names a network API"
fi
others=$(grep -l "curl" app/*.blood engine/*.blood | grep -v "^app/polish.blood$" || true)
if [ -n "$others" ]; then fail "curl is named outside app/polish.blood: $others"; fi
echo "check-offline: ok"
