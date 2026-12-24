/*
 * Compatibility aliases for the original nftables backend.
 *
 * This backend was written against libnftnl's historical nft_* compatibility
 * API. Recent libnftnl releases expose the nftnl_* API instead. Map the old
 * names here so production logic remains readable while using public APIs.
 */
#ifndef MINIUPNPD_NFTNLRDR_COMPAT_H
#define MINIUPNPD_NFTNLRDR_COMPAT_H

#include <libnftnl/common.h>
#include <libnftnl/rule.h>
#include <libnftnl/expr.h>

#define nft_rule nftnl_rule
#define nft_rule_expr nftnl_expr
#define nft_rule_expr_iter nftnl_expr_iter

#define nft_rule_alloc nftnl_rule_alloc
#define nft_rule_free nftnl_rule_free
#define nft_rule_nlmsg_parse nftnl_rule_nlmsg_parse
#define nft_rule_nlmsg_build_hdr nftnl_rule_nlmsg_build_hdr
#define nft_rule_nlmsg_build_payload nftnl_rule_nlmsg_build_payload
#define nft_rule_add_expr nftnl_rule_add_expr

#define nft_rule_attr_get_data nftnl_rule_get_data
#define nft_rule_attr_get_u32 nftnl_rule_get_u32
#define nft_rule_attr_set nftnl_rule_set
#define nft_rule_attr_set_str nftnl_rule_set_str
#define nft_rule_attr_set_data nftnl_rule_set_data
#define nft_rule_attr_set_u32 nftnl_rule_set_u32
#define nft_rule_attr_set_u64 nftnl_rule_set_u64

#define nft_rule_expr_alloc nftnl_expr_alloc
#define nft_rule_expr_get nftnl_expr_get
#define nft_rule_expr_get_str nftnl_expr_get_str
#define nft_rule_expr_get_u32 nftnl_expr_get_u32
#define nft_rule_expr_get_u64 nftnl_expr_get_u64
#define nft_rule_expr_set nftnl_expr_set
#define nft_rule_expr_set_u16 nftnl_expr_set_u16
#define nft_rule_expr_set_u32 nftnl_expr_set_u32
#define nft_rule_expr_iter_create nftnl_expr_iter_create
#define nft_rule_expr_iter_destroy nftnl_expr_iter_destroy
#define nft_rule_expr_iter_next nftnl_expr_iter_next

#define NFT_OUTPUT_DEFAULT NFTNL_OUTPUT_DEFAULT

#define NFT_RULE_ATTR_FAMILY NFTNL_RULE_FAMILY
#define NFT_RULE_ATTR_TABLE NFTNL_RULE_TABLE
#define NFT_RULE_ATTR_CHAIN NFTNL_RULE_CHAIN
#define NFT_RULE_ATTR_HANDLE NFTNL_RULE_HANDLE
#define NFT_RULE_ATTR_POSITION NFTNL_RULE_POSITION
#define NFT_RULE_ATTR_USERDATA NFTNL_RULE_USERDATA

#define NFT_RULE_EXPR_ATTR_NAME NFTNL_EXPR_NAME

#define NFT_EXPR_BITWISE_DREG NFTNL_EXPR_BITWISE_DREG
#define NFT_EXPR_BITWISE_LEN NFTNL_EXPR_BITWISE_LEN
#define NFT_EXPR_BITWISE_MASK NFTNL_EXPR_BITWISE_MASK
#define NFT_EXPR_BITWISE_SREG NFTNL_EXPR_BITWISE_SREG
#define NFT_EXPR_BITWISE_XOR NFTNL_EXPR_BITWISE_XOR
#define NFT_EXPR_CMP_DATA NFTNL_EXPR_CMP_DATA
#define NFT_EXPR_CMP_OP NFTNL_EXPR_CMP_OP
#define NFT_EXPR_CMP_SREG NFTNL_EXPR_CMP_SREG
#define NFT_EXPR_CTR_BYTES NFTNL_EXPR_CTR_BYTES
#define NFT_EXPR_CTR_PACKETS NFTNL_EXPR_CTR_PACKETS
#define NFT_EXPR_IMM_DATA NFTNL_EXPR_IMM_DATA
#define NFT_EXPR_IMM_DREG NFTNL_EXPR_IMM_DREG
#define NFT_EXPR_IMM_VERDICT NFTNL_EXPR_IMM_VERDICT
#define NFT_EXPR_META_DREG NFTNL_EXPR_META_DREG
#define NFT_EXPR_META_KEY NFTNL_EXPR_META_KEY
#define NFT_EXPR_NAT_FAMILY NFTNL_EXPR_NAT_FAMILY
#define NFT_EXPR_NAT_REG_ADDR_MAX NFTNL_EXPR_NAT_REG_ADDR_MAX
#define NFT_EXPR_NAT_REG_ADDR_MIN NFTNL_EXPR_NAT_REG_ADDR_MIN
#define NFT_EXPR_NAT_REG_PROTO_MAX NFTNL_EXPR_NAT_REG_PROTO_MAX
#define NFT_EXPR_NAT_REG_PROTO_MIN NFTNL_EXPR_NAT_REG_PROTO_MIN
#define NFT_EXPR_NAT_TYPE NFTNL_EXPR_NAT_TYPE
#define NFT_EXPR_PAYLOAD_BASE NFTNL_EXPR_PAYLOAD_BASE
#define NFT_EXPR_PAYLOAD_DREG NFTNL_EXPR_PAYLOAD_DREG
#define NFT_EXPR_PAYLOAD_LEN NFTNL_EXPR_PAYLOAD_LEN
#define NFT_EXPR_PAYLOAD_OFFSET NFTNL_EXPR_PAYLOAD_OFFSET

#endif /* MINIUPNPD_NFTNLRDR_COMPAT_H */
