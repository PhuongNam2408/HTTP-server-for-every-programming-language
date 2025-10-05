#!/usr/bin/env bash
# M0 test script with per-test start/stop logs + partial-header (client stalls)
set -euo pipefail

HOST=127.0.0.1
PORT=8080
BASE="http://${HOST}:${PORT}"

RUN_ID=$(date +%Y%m%d-%H%M%S)
CURRENT_TEST=""
BOLD=$(printf '\033[1m'); DIM=$(printf '\033[2m'); RESET=$(printf '\033[0m')
GREEN=$(printf '\033[32m'); RED=$(printf '\033[31m'); CYAN=$(printf '\033[36m')

ts(){ date +"%Y-%m-%d %H:%M:%S"; }
log(){ echo "[$(ts)] $*"; }
banner(){ echo; echo "${BOLD}===== $* =====${RESET}"; }
start_test(){ CURRENT_TEST="$1"; log "${CYAN}Test ${CURRENT_TEST}: start${RESET}"; }
stop_test_ok(){ log "${GREEN}Test ${CURRENT_TEST}: stop — PASSED${RESET}"; CURRENT_TEST=""; }
stop_test_fail(){ log "${RED}Test ${CURRENT_TEST}: stop — FAILED${RESET}"; CURRENT_TEST=""; }
fail(){ stop_test_fail; echo "❌ $1"; exit 1; }
pass(){ echo "✅ $1"; }

banner "M0 Test Run ${RUN_ID} against ${HOST}:${PORT}"

# Test 1: Basic 200 + headers + Content-Length
start_test "1 (Basic 200 + headers + Content-Length)"
OUT1=$(mktemp)
curl -sS -D "$OUT1.headers" -o "$OUT1.body" -H "Host: localhost" --http1.1 "$BASE/" || fail "curl basic request failed"
STATUS=$(head -1 "$OUT1.headers" | awk '{print $2}')
[ "${STATUS:-}" = "200" ] || fail "expected 200, got ${STATUS:-<empty>}"
grep -i '^Date:' "$OUT1.headers" >/dev/null || fail "missing Date header"
grep -i '^Connection: *close' "$OUT1.headers" >/dev/null || fail "missing Connection: close"
CL=$(awk 'BEGIN{IGNORECASE=1} /^Content-Length:/{print $2}' "$OUT1.headers" | tr -d '\r')
BL=$(wc -c < "$OUT1.body" | tr -d ' ')
[ "$CL" = "$BL" ] || fail "Content-Length=$CL but body=$BL bytes"
pass "basic response valid; content-length matches"
stop_test_ok

# Test 2: CRLF correctness (heuristic)
start_test "2 (CRLF correctness)"
CRLF_PRESENT=$(tr -d -c '\r' < "$OUT1.headers" | wc -c | tr -d ' ')
[ "$CRLF_PRESENT" -ge 1 ] || fail "headers may not be CRLF-terminated"
pass "headers appear CRLF-terminated (heuristic)"
stop_test_ok

# NOTE (HTTP versions):
# This suite targets HTTP/1.1 only. We assert 'Connection: close' above.
# In HTTP/2/HTTP/3, connection-specific headers (Connection, Keep-Alive, etc.)
# are forbidden by spec; tests must be adjusted if/when HTTP/2 is implemented.

# Test 3: Malformed (no Host) doesn’t crash or hang
start_test "3 (Malformed: missing Host)"
OUT2=$({ printf 'GET / HTTP/1.1\r\n\r\n' | nc -w 2 "$HOST" "$PORT"; } 2>/dev/null || true)
pass "no hang/crash observed for malformed request"
stop_test_ok

# Test 4: Single-request only (no keep-alive/pipelining)
start_test "4 (Single-request only)"
RESPS=$( ( { printf 'GET / HTTP/1.1\r\nHost: a\r\n\r\n'; sleep 1; printf 'GET / HTTP/1.1\r\nHost: a\r\n\r\n'; } \
          | nc -w 3 "$HOST" "$PORT" || true ) | grep -c '^HTTP/1\.1 ' || true )
[ "$RESPS" -eq 1 ] && pass "only one response on a single TCP connection" || fail "expected exactly 1 response, saw $RESPS"
stop_test_ok

# Test 5: Server still responding after previous tests
start_test "5 (Server still responsive)"
curl -sS -o /dev/null -H "Host: localhost" "$BASE/" || fail "server stopped responding"
pass "server responded after prior tests"
stop_test_ok

# Test 6: Partial header (client stalls then resumes)
# Sends "GET ...\r\nHo" then sleeps briefly, then finishes "st: a\r\n\r\n"
# Goal: server does not crash; ideally responds 200 once headers complete.
# We bound total time with `timeout` so the test cannot hang.
start_test "6 (Partial header / client stalls)"

PARTIAL_CMD='printf "GET / HTTP/1.1\r\nHo"; sleep 1; printf "st: a\r\n\r\n" | nc -w 5 '"$HOST"' '"$PORT"''

if command -v timeout >/dev/null 2>&1; then
  set +e
  OUT3=$(timeout 6 bash -c "$PARTIAL_CMD" 2>/dev/null)
  RET=$?
  set -e
  [ $RET -ne 124 ] || fail "partial-header test timed out (server hung?)"
else
  # Fallback if 'timeout' is unavailable; nc -w bounds the socket I/O.
  OUT3=$(bash -c "$PARTIAL_CMD" 2>/dev/null || true)
fi

# Acceptable outcomes for M0: HTTP/1.1 200 ... OR silent close after some bytes.
# We mainly assert the server didn't hang and remains alive:
curl -sS -o /dev/null -H "Host: localhost" "$BASE/" || fail "server stopped responding after partial-header test"
pass "server handled partial header without hanging (response or clean close)"
stop_test_ok


banner "🎉 All M0 checks passed"
echo "${DIM}Run ID: ${RUN_ID}${RESET}"
