#!/usr/bin/env python3
"""Compile and exercise the real GRO-cell receive helper's RX status contract."""

import shutil
import subprocess
import tempfile
from pathlib import Path


HEADER = Path("trunk/linux-4.4.x/include/net/gro_cells.h")
SIGNATURE = "static inline int gro_cells_receive("


PREAMBLE = r'''#include <stdio.h>
#include <stdlib.h>

#define IFF_UP 0x01
#define NETIF_F_GRO 0x01
#define NET_RX_SUCCESS 0
#define NET_RX_DROP 1
#define NET_RX_CN_MOD 3
#define unlikely(value) (value)

struct sk_buff_head {
        unsigned int len;
};
struct napi_struct {
        unsigned int scheduled;
};
struct net_device {
        unsigned int flags;
        unsigned int features;
        unsigned long rx_dropped;
};
struct sk_buff {
        struct net_device *dev;
        int cloned;
        int freed;
};
struct gro_cell {
        struct sk_buff_head napi_skbs;
        struct napi_struct napi;
};
struct gro_cells {
        struct gro_cell *cells;
};

static unsigned int rcu_depth;
static unsigned int netif_rx_calls;
static int netif_rx_result;
static unsigned int netdev_max_backlog = 10;

static void rcu_read_lock(void)
{
        ++rcu_depth;
}

static void rcu_read_unlock(void)
{
        if (rcu_depth == 0) {
                fprintf(stderr, "unbalanced RCU unlock\n");
                exit(2);
        }
        --rcu_depth;
}

static int netif_rx(struct sk_buff *skb)
{
        (void)skb;
        ++netif_rx_calls;
        return netif_rx_result;
}

static int skb_cloned(const struct sk_buff *skb)
{
        return skb->cloned;
}

static struct gro_cell *this_cpu_ptr(struct gro_cell *cells)
{
        return cells;
}

static unsigned int skb_queue_len(const struct sk_buff_head *queue)
{
        return queue->len;
}

static void atomic_long_inc(unsigned long *value)
{
        ++*value;
}

static void kfree_skb(struct sk_buff *skb)
{
        skb->freed = 1;
}

static void __skb_queue_tail(struct sk_buff_head *queue, struct sk_buff *skb)
{
        (void)skb;
        ++queue->len;
}

static void napi_schedule(struct napi_struct *napi)
{
        ++napi->scheduled;
}

static int check(int condition, const char *name)
{
        if (!condition) {
                fprintf(stderr, "GRO cells regression failed: %s\n", name);
                return 1;
        }
        return 0;
}
'''

TESTS = r'''
int main(void)
{
        struct net_device dev;
        struct sk_buff skb;
        struct gro_cell cell;
        struct gro_cells gcells;
        int result;
        int failures = 0;

        dev.flags = IFF_UP;
        dev.features = NETIF_F_GRO;
        dev.rx_dropped = 0;
        skb.dev = &dev;
        skb.cloned = 0;
        skb.freed = 0;
        cell.napi_skbs.len = 0;
        cell.napi.scheduled = 0;

        /* The fallback must preserve netif_rx's congestion/status result. */
        gcells.cells = NULL;
        netif_rx_result = NET_RX_CN_MOD;
        result = gro_cells_receive(&gcells, &skb);
        failures += check(result == NET_RX_CN_MOD, "netif_rx result propagation");
        failures += check(netif_rx_calls == 1, "netif_rx fallback call");
        failures += check(rcu_depth == 0, "fallback releases RCU read lock");

        /* A down interface drops and accounts for the packet. */
        dev.flags = 0;
        gcells.cells = &cell;
        skb.freed = 0;
        result = gro_cells_receive(&gcells, &skb);
        failures += check(result == NET_RX_DROP, "interface-down drop result");
        failures += check(skb.freed == 1, "interface-down frees packet");
        failures += check(dev.rx_dropped == 1, "interface-down increments drop counter");
        failures += check(rcu_depth == 0, "drop releases RCU read lock");

        /* A full per-CPU backlog also returns NET_RX_DROP. */
        dev.flags = IFF_UP;
        cell.napi_skbs.len = netdev_max_backlog + 1;
        skb.freed = 0;
        result = gro_cells_receive(&gcells, &skb);
        failures += check(result == NET_RX_DROP, "backlog drop result");
        failures += check(skb.freed == 1, "backlog drop frees packet");
        failures += check(dev.rx_dropped == 2, "backlog drop increments drop counter");
        failures += check(rcu_depth == 0, "backlog drop releases RCU read lock");

        /* Successfully queued packets return NET_RX_SUCCESS and schedule NAPI. */
        cell.napi_skbs.len = 0;
        skb.freed = 0;
        result = gro_cells_receive(&gcells, &skb);
        failures += check(result == NET_RX_SUCCESS, "queued packet success result");
        failures += check(cell.napi_skbs.len == 1, "packet queued");
        failures += check(cell.napi.scheduled == 1, "NAPI scheduled");
        failures += check(rcu_depth == 0, "success releases RCU read lock");

        return failures ? 1 : 0;
}
'''


def extract_function(source: str) -> str:
    start = source.find(SIGNATURE)
    if start < 0:
        raise AssertionError("gro_cells_receive(int) definition not found")
    brace = source.find("{", start)
    if brace < 0:
        raise AssertionError("gro_cells_receive definition has no body")
    depth = 0
    for pos in range(brace, len(source)):
        if source[pos] == "{":
            depth += 1
        elif source[pos] == "}":
            depth -= 1
            if depth == 0:
                return source[start:pos + 1]
    raise AssertionError("unterminated gro_cells_receive definition")


def main() -> None:
    source = HEADER.read_text(encoding="utf-8")
    function = extract_function(source)
    if "return res;" not in function:
        raise AssertionError("gro_cells_receive must return the selected RX status")
    compiler = shutil.which("cc")
    if not compiler:
        raise SystemExit("C compiler is required for the GRO cells regression")

    with tempfile.TemporaryDirectory(prefix="gro-cells-rx-status-") as tmp:
        root = Path(tmp)
        harness = root / "gro_cells_receive.c"
        executable = root / "gro_cells_receive"
        harness.write_text(PREAMBLE + "\n" + function + "\n" + TESTS,
                           encoding="utf-8")
        build = subprocess.run(
            [compiler, "-std=gnu89", "-Wall", "-Wextra", "-Werror",
             "-fsanitize=address,undefined", "-fno-omit-frame-pointer",
             str(harness), "-o", str(executable)],
            text=True, capture_output=True, check=False)
        if build.returncode:
            raise AssertionError(build.stdout + build.stderr)
        run = subprocess.run([str(executable)], text=True,
                             capture_output=True, check=False)
        if run.returncode:
            raise AssertionError(run.stdout + run.stderr)

    print("GRO cells receive RX status and drop accounting: PASS")


if __name__ == "__main__":
    main()
