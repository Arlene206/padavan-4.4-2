#!/usr/bin/env python3
"""Compile production nft expression helpers with injected allocation failures."""
from pathlib import Path
import os
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/miniupnpd/miniupnpd-2.x/netfilter_nft/nftnlrdr_misc.c").read_text()


def extract(signature: str) -> str:
    pos = SOURCE.index(signature)
    start = SOURCE.rfind("\nstatic ", 0, pos) + 1
    brace = SOURCE.index("{", pos)
    depth = 0
    state = "code"
    quote = ""
    i = brace
    while i < len(SOURCE):
        c = SOURCE[i]
        n = SOURCE[i + 1] if i + 1 < len(SOURCE) else ""
        if state == "line":
            if c == "\n": state = "code"
        elif state == "block":
            if c == "*" and n == "/": state = "code"; i += 1
        elif state == "quote":
            if c == "\\": i += 1
            elif c == quote: state = "code"
        elif c == "/" and n == "/": state = "line"; i += 1
        elif c == "/" and n == "*": state = "block"; i += 1
        elif c in ('"', "'"): state = "quote"; quote = c
        elif c == "{": depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0: return SOURCE[start:i + 1]
        i += 1
    raise AssertionError("unterminated helper: " + signature)


HELPERS = "\n".join(extract(s) for s in (
    "nft_expr_allocation_failed(", "nft_rule_allocation_failed(",
    "nft_rule_free_error(", "expr_add_payload(", "expr_add_cmp(",
    "expr_add_meta(", "expr_set_reg_val_u32(", "expr_set_reg_val_u16(",
    "expr_set_reg_verdict(", "expr_add_nat(",
))
PREAMBLE = r"""
#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <syslog.h>
#include <netinet/in.h>
#define LOG_ERR 3
#define UNUSED(x) ((void)(x))
#define NFT_EXPR_PAYLOAD_BASE 1
#define NFT_EXPR_PAYLOAD_DREG 2
#define NFT_EXPR_PAYLOAD_OFFSET 3
#define NFT_EXPR_PAYLOAD_LEN 4
#define NFT_EXPR_CMP_SREG 5
#define NFT_EXPR_CMP_OP 6
#define NFT_EXPR_CMP_DATA 7
#define NFT_EXPR_META_KEY 8
#define NFT_EXPR_META_DREG 9
#define NFT_EXPR_IMM_DREG 10
#define NFT_EXPR_IMM_DATA 11
#define NFT_EXPR_IMM_VERDICT 12
#define NFT_EXPR_NAT_TYPE 13
#define NFT_EXPR_NAT_FAMILY 14
#define NFT_EXPR_NAT_REG_ADDR_MIN 15
#define NFT_EXPR_NAT_REG_ADDR_MAX 16
#define NFT_EXPR_NAT_REG_PROTO_MIN 17
#define NFT_EXPR_NAT_REG_PROTO_MAX 18
#define NFT_REG_1 1
#define NFT_REG_2 2
#define NFT_REG_VERDICT 0
#define NFT_NAT_SNAT 1
#define NF_ACCEPT 1
enum nft_registers { NFT_REG_TEST_1 = 1, NFT_REG_TEST_2 = 2 };
struct nft_rule { unsigned int count; };
struct nft_rule_expr { char name[16]; };
static int alloc_count, fail_at, adds, frees, logs;
void syslog(int p, const char *f, ...) { (void)p; (void)f; ++logs; errno = EBUSY; }
struct nft_rule_expr *nft_rule_expr_alloc(const char *name)
{
    struct nft_rule_expr *e;
    ++alloc_count;
    if (fail_at && alloc_count == fail_at) { errno = ENOMEM; return NULL; }
    e = calloc(1, sizeof(*e));
    if (e) snprintf(e->name, sizeof(e->name), "%s", name);
    return e;
}
void nft_rule_expr_set_u32(struct nft_rule_expr *e, unsigned int a, uint32_t v) { (void)e; (void)a; (void)v; }
void nft_rule_expr_set_u16(struct nft_rule_expr *e, unsigned int a, uint16_t v) { (void)e; (void)a; (void)v; }
void nft_rule_expr_set(struct nft_rule_expr *e, unsigned int a, const void *d, unsigned int n) { (void)e; (void)a; (void)d; (void)n; }
void nft_rule_add_expr(struct nft_rule *r, struct nft_rule_expr *e) { assert(r && e); ++r->count; ++adds; free(e); }
void nft_rule_free(struct nft_rule *r) { ++frees; free(r); errno = EBUSY; }
static void reset(int fail) { alloc_count = 0; fail_at = fail; adds = frees = logs = 0; errno = 0; }
"""
TESTS = r"""
int main(void)
{
    struct nft_rule r = {0};
    int value = 5, fail;
    reset(1); assert(expr_add_payload(&r, 1, 1, 0, 4) == -1 && errno == ENOMEM);
    reset(1); assert(expr_add_cmp(&r, 1, 0, &value, sizeof(value)) == -1 && errno == ENOMEM);
    reset(1); assert(expr_add_meta(&r, 1, 1) == -1 && errno == ENOMEM);
    reset(1); assert(expr_set_reg_val_u32(&r, NFT_REG_TEST_1, 7) == -1 && errno == ENOMEM);
    reset(1); assert(expr_set_reg_val_u16(&r, NFT_REG_TEST_2, 7) == -1 && errno == ENOMEM);
    reset(1); assert(expr_set_reg_verdict(&r, NF_ACCEPT) == -1 && errno == ENOMEM);
    for (fail = 1; fail <= 3; ++fail) {
        struct nft_rule *partial = calloc(1, sizeof(*partial));
        assert(partial);
        reset(fail);
        assert(expr_add_nat(partial, NFT_NAT_SNAT, AF_INET, 0x01020304, 1234, 0) == -1);
        assert(errno == ENOMEM);
        assert(nft_rule_free_error(partial) == NULL && errno == ENOMEM && frees == 1);
    }
    reset(1); assert(nft_rule_allocation_failed() == NULL && errno == ENOMEM && logs == 1);
    reset(0);
    assert(expr_add_payload(&r, 1, 1, 0, 4) == 0);
    assert(expr_add_cmp(&r, 1, 0, &value, sizeof(value)) == 0);
    assert(expr_add_meta(&r, 1, 1) == 0);
    assert(expr_set_reg_val_u32(&r, NFT_REG_TEST_1, 7) == 0);
    assert(expr_set_reg_val_u16(&r, NFT_REG_TEST_2, 7) == 0);
    assert(expr_set_reg_verdict(&r, NF_ACCEPT) == 0);
    assert(expr_add_nat(&r, NFT_NAT_SNAT, AF_INET, 0x01020304, 1234, 0) == 0);
    assert(r.count == 9);
    puts("MiniUPnP nft expression OOM regression: PASS");
    return 0;
}
"""


def main() -> None:
    source = PREAMBLE + "\n" + HELPERS + "\n" + TESTS
    with tempfile.TemporaryDirectory(prefix="miniupnp-nft-oom-") as temp:
        cfile = Path(temp) / "nft_oom.c"
        binary = Path(temp) / "nft_oom"
        cfile.write_text(source)
        subprocess.run(
            [os.environ.get("CC", "cc"), "-std=gnu89", "-Wall", "-Wextra",
             "-Werror", "-fsanitize=address,undefined", "-fno-omit-frame-pointer",
             str(cfile), "-o", str(binary)],
            cwd=ROOT, check=True,
        )
        env = os.environ.copy()
        env["ASAN_OPTIONS"] = "detect_leaks=1:abort_on_error=1"
        env["UBSAN_OPTIONS"] = "halt_on_error=1"
        subprocess.run([str(binary)], cwd=ROOT, env=env, check=True)


if __name__ == "__main__":
    main()
