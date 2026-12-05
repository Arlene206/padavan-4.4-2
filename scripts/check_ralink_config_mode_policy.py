#!/usr/bin/env python3
"""Guard the RT3352 MII config generator against legacy mode-read fallback."""

import re
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/rc/src/ralink.c"
POLICY = ROOT / "trunk/user/rc/src/ralink_config_mode_policy.h"
TEST = ROOT / "trunk/user/rc/src/tests/ralink_config_mode_policy.c"
STATE_JS = ROOT / "trunk/user/www/n56u_ribbon_fixed/state.js"
GENERAL_JS = ROOT / "trunk/user/www/n56u_ribbon_fixed/general.js"
DICT_DIR = ROOT / "trunk/user/www/dict"
SSID_JS_TEST = ROOT / "scripts/test_ssid_utf8_length.js"
WIRELESS_JS = ROOT / "trunk/user/www/n56u_ribbon_fixed/wireless.js"
WIRELESS_2G_JS = ROOT / "trunk/user/www/n56u_ribbon_fixed/wireless_2g.js"
RADIUS_5G_ASP = ROOT / "trunk/user/www/n56u_ribbon_fixed/Advanced_WSecurity_Content.asp"
RADIUS_2G_ASP = ROOT / "trunk/user/www/n56u_ribbon_fixed/Advanced_WSecurity2g_Content.asp"
LAN_ASP = ROOT / "trunk/user/www/n56u_ribbon_fixed/Advanced_LAN_Content.asp"
WIRELESS_TEST = ROOT / "trunk/user/rc/src/tests/wireless_radio_policy.c"
FILE_HELPER = ROOT / "trunk/user/rc/src/ralink_config_file.h"
FILE_TEST = ROOT / "trunk/user/rc/src/tests/ralink_config_file.c"


def function_body(source: str, signature: str) -> str:
    start = source.find(signature)
    if start < 0:
        raise AssertionError("missing function: " + signature)
    opening = source.find("{", start)
    if opening < 0:
        raise AssertionError("missing function body: " + signature)

    depth = 0
    for index in range(opening, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[start:index + 1]
    raise AssertionError("unterminated function: " + signature)

def control_block_body(source: str, condition: str, start: int = 0) -> str:
    condition_start = source.find(condition, start)
    if condition_start < 0:
        raise AssertionError("missing control block: " + condition)
    opening = condition_start + len(condition)
    while opening < len(source) and source[opening].isspace():
        opening += 1
    if opening >= len(source) or source[opening] != "{":
        raise AssertionError("control block is not braced: " + condition)

    depth = 0
    for index in range(opening, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[opening + 1:index]
    raise AssertionError("unterminated control block: " + condition)



def main() -> None:
    source = SOURCE.read_text(encoding="utf-8")
    policy = POLICY.read_text(encoding="utf-8")
    test = TEST.read_text(encoding="utf-8")
    state_js = STATE_JS.read_text(encoding="utf-8")
    general_js = GENERAL_JS.read_text(encoding="utf-8")
    ssid_js_test = SSID_JS_TEST.read_text(encoding="utf-8")
    wireless_js = WIRELESS_JS.read_text(encoding="utf-8")
    wireless_2g_js = WIRELESS_2G_JS.read_text(encoding="utf-8")
    radius_5g_asp = RADIUS_5G_ASP.read_text(encoding="utf-8")
    radius_2g_asp = RADIUS_2G_ASP.read_text(encoding="utf-8")
    lan_asp = LAN_ASP.read_text(encoding="utf-8")
    wireless_test = WIRELESS_TEST.read_text(encoding="utf-8")
    file_helper = FILE_HELPER.read_text(encoding="utf-8")
    file_test = FILE_TEST.read_text(encoding="utf-8")
    open_atomic = function_body(
        file_helper,
        "ralink_config_open_atomic(",
    )
    generator = function_body(
        source,
        "gen_ralink_config(int is_soc_ap, int is_aband, int disable_autoscan)",
    )
    generator_compact = "".join(generator.split())
    assert not re.search(
        r"\bnvram_(?:wlan_)?(?:safe_)?get[A-Za-z0-9_]*\s*\(|\bnvram_(?:match|invmatch)\s*\(",
        generator,
    )
    sensitive_clear = function_body(
        source,
        "ralink_config_sensitive_clear_return(void *buffer,",
    )
    sensitive_clear_compact = "".join(sensitive_clear.split())
    assert "volatileunsignedchar*cursor=(volatileunsignedchar*)buffer;" in sensitive_clear_compact
    assert "while(length>0){*cursor++=0;--length;}" in sensitive_clear_compact
    generator_returns = re.findall(r"(?m)^\s*return\s+([^;]+);", generator)
    assert generator_returns
    assert all(
        re.fullmatch(
            r"ralink_config_sensitive_clear_return\(&auth_snapshot,sizeof\(auth_snapshot\),(-1|0|1)\)",
            "".join(return_value.split()),
        )
        for return_value in generator_returns
    )
    snapshot_call = "auth_snapshot_status=ralink_config_auth_snapshot_status(is_aband,&auth_snapshot)"
    phy_mode_call = "i_phy_mode=calc_phy_mode(auth_snapshot.gmode,is_aband)"
    snapshot_failure_gate = "if(auth_snapshot_status!=0)"
    assert snapshot_call in generator_compact
    assert phy_mode_call in generator_compact
    assert snapshot_failure_gate in generator_compact
    assert generator_compact.index(snapshot_call) < generator_compact.index(snapshot_failure_gate) < generator_compact.index(phy_mode_call)
    assert "i_channel=auth_snapshot.channel" in generator_compact
    assert "i_pmfr=auth_snapshot.pmf_required" in generator_compact
    assert "i_pmfsha256=auth_snapshot.pmf_sha256" in generator_compact
    assert 'nvram_wlan_get_int(is_aband,"pmf")' not in generator_compact
    assert 'nvram_wlan_get_int(is_aband,"pmfsha256")' not in generator_compact
    assert "auth_snapshot.ht_bw" in generator_compact
    assert "p_str=auth_snapshot.wme_no_ack" in generator_compact
    assert 'nvram_wlan_get(is_aband,"wme_no_ack")' not in generator_compact
    assert 'i_val=(strcmp(p_str,"on"))?0:1' in generator_compact
    assert 'nvram_wlan_get_int(is_aband,"HT_BW")' not in generator_compact
    for field, key in (
        ("wme", "wme"),
        ("ht_amsdu", "HT_AMSDU"),
        ("ht_80211kv", "HT_80211KV"),
        ("ht_80211r", "HT_80211R"),
    ):
        assert f"auth_snapshot.{field}" in generator_compact
        assert f'nvram_wlan_get_int(is_aband,"{key}")' not in generator_compact
    assert 'nvram_wlan_get_int(is_aband,"gmode")' not in generator_compact
    assert 'nvram_wlan_get_int(is_aband,"channel")' not in generator_compact
    assert "auth_snapshot.stream_tx" in generator_compact
    assert "auth_snapshot.stream_rx" in generator_compact
    assert 'nvram_wlan_get_int(is_aband,"stream_tx")' not in generator_compact
    assert 'nvram_wlan_get_int(is_aband,"stream_rx")' not in generator_compact
    assert "ralink_config_stream_count_resolve(" in generator_compact
    assert "i_val=auth_snapshot.beacon_period" in generator_compact
    assert "i_val=auth_snapshot.dtim_period" in generator_compact
    assert 'nvram_wlan_get_int(is_aband,"bcn")' not in generator_compact
    assert 'nvram_wlan_get_int(is_aband,"dtim")' not in generator_compact
    assert "auth_snapshot.tx_preamble" in generator_compact
    assert 'nvram_wlan_get_int(is_aband,"preamble")' not in generator_compact
    assert "auth_snapshot.rts_threshold" in generator_compact
    assert "auth_snapshot.frag_threshold" in generator_compact
    assert 'nvram_wlan_get_int(is_aband,"rts")' not in generator_compact
    assert 'nvram_wlan_get_int(is_aband,"frag")' not in generator_compact
    assert "auth_snapshot.tx_burst" in generator_compact
    assert "auth_snapshot.pkt_aggregate" in generator_compact
    assert 'nvram_wlan_get_int(is_aband,"TxBurst")' not in generator_compact
    assert 'nvram_wlan_get_int(is_aband,"PktAggregate")' not in generator_compact
    assert "auth_snapshot.bg_protection" in generator_compact
    assert 'nvram_wlan_get(is_aband,"gmode_protection")' not in generator_compact
    assert "auth_snapshot.apsd_capable" in generator_compact
    assert 'nvram_wlan_get_int(is_aband,"APSDCapable")' not in generator_compact
    assert generator_compact.count("auth_snapshot.apsd_capable") >= 3
    assert generator_compact.count("auth_snapshot.ht_rdg") == 2
    assert generator_compact.count("auth_snapshot.ht_opmode") == 4
    assert 'nvram_wlan_get_int(is_aband,"HT_OpMode")' not in generator_compact
    assert "i_gfe" not in generator_compact
    assert "auth_snapshot.ht_mpdu_density" in generator_compact
    assert generator_compact.count("auth_snapshot.ht_auto_ba") == 2
    assert 'nvram_wlan_get_int(is_aband,"HT_AutoBA")' not in generator_compact
    assert 'nvram_wlan_get_int(is_aband,"HT_MpduDensity")' not in generator_compact
    assert "auth_snapshot.ht_ba_win_size" in generator_compact
    assert "auth_snapshot.ht_stbc" in generator_compact
    assert "auth_snapshot.vht_stbc" in generator_compact
    assert "auth_snapshot.ht_ldpc" in generator_compact
    assert "auth_snapshot.vht_ldpc" in generator_compact
    assert "auth_snapshot.flag_greenap" in generator_compact
    assert 'fprintf(fp,"G_BAND_256QAM=%d\\n",auth_snapshot.turbo_qam)' in generator_compact
    assert "auth_snapshot.turbo_qam" in generator_compact
    assert 'nvram_wlan_get_int(0,"turbo_qam")' not in generator_compact
    assert "auth_snapshot.band_steering" in generator_compact
    assert "auth_snapshot.igmp_sn_enable" in generator_compact
    assert "i_val=auth_snapshot.igmp_sn_enable" in generator_compact
    assert 'nvram_wlan_get_int(is_aband,"IgmpSnEnable")' not in generator_compact
    assert "auth_snapshot.mumimo" in generator_compact
    assert generator_compact.count("auth_snapshot.mumimo") == 2
    assert "auth_snapshot.txbf_enabled" in generator_compact
    assert generator_compact.count("auth_snapshot.txbf_enabled") == 3
    assert "auth_snapshot.mcs_mode" in generator_compact
    assert "auth_snapshot.guest_mcs_mode" in generator_compact
    assert "calc_fixed_tx_mode(auth_snapshot.mcs_mode,is_aband,i_phy_mode,&i_val_mbss[0])" in generator_compact
    assert "calc_mcast_tx_mode(auth_snapshot.mrate,is_aband,&i_mmcs)" in generator_compact
    assert 'nvram_wlan_get_int(is_aband,"mrate")' not in generator_compact
    assert "auth_snapshot.ht_extcha" in generator_compact
    assert 'nvram_wlan_get_int(0,"HT_EXTCHA")' not in generator_compact
    assert "calc_fixed_tx_mode(auth_snapshot.guest_mcs_mode,is_aband,i_phy_mode,&i_val_mbss[1])" in generator_compact
    assert 'nvram_wlan_get_int(is_aband,"mcs_mode")' not in generator_compact
    assert 'nvram_wlan_get_int(is_aband,"guest_mcs_mode")' not in generator_compact
    ht_extcha_start = generator.index("// HT_EXTCHA")
    ht_extcha_end = generator.index("//HT_BW", ht_extcha_start)
    ht_extcha_output = generator[ht_extcha_start:ht_extcha_end]
    ht_extcha_output_compact = "".join(ht_extcha_output.split())
    assert "i_val=auth_snapshot.ht_extcha;" in ht_extcha_output_compact
    assert "if((i_channel>=0)&&(i_channel<=7))" in ht_extcha_output_compact
    assert "((i_channel_max-i_channel)<4)?0:1" in ht_extcha_output_compact
    assert "if(i_channel>=1&&i_channel<=4)i_val=1;" in ht_extcha_output_compact
    assert "elseif(i_val>i_EXTCHA_MAX)i_val=0;" in ht_extcha_output_compact
    assert "elsei_HTBW_MAX=0;" in ht_extcha_output_compact
    assert "switch(i_channel)" in ht_extcha_output_compact
    assert "case36:" in ht_extcha_output_compact
    assert "case40:" in ht_extcha_output_compact
    assert "default:i_HTBW_MAX=0;" in ht_extcha_output_compact
    assert 'nvram_wlan_get_int' not in ht_extcha_output
    txbf_output_start = generator.index("// ITxBfEn")
    txbf_output_end = generator.index("//AccessPolicy0", txbf_output_start)
    txbf_output = generator[txbf_output_start:txbf_output_end]
    assert "if (is_aband)" in txbf_output
    assert txbf_output.count("auth_snapshot.txbf_enabled") == 3
    assert "nvram_wlan_get_int" not in txbf_output
    assert 'nvram_wlan_get_int(1,"txbf")' not in generator_compact
    assert 'nvram_wlan_get_int(1,"txbf_en")' not in generator_compact
    assert 'nvram_wlan_get_int(1,"mumimo")' not in generator_compact
    assert 'nvram_wlan_get_int(is_aband,"greenap")' not in generator_compact
    assert 'nvram_wlan_get_int(1,"band_steering")' not in generator_compact
    assert 'nvram_wlan_get_int(is_aband,"ldpc")' not in generator_compact
    assert 'nvram_wlan_get_int(is_aband,"stbc")' not in generator_compact
    assert 'nvram_wlan_get_int(is_aband,"HT_BAWinSize")' not in generator_compact
    assert 'nvram_wlan_get_int(is_aband,"HT_RDG")' not in generator_compact

    two_ghz_region = generator.index("//CountryRegion")
    two_ghz_branch = control_block_body(
        generator, "if (!is_aband)", two_ghz_region,
    )
    assert 'symlink_sku_file(sku_file, "",' in two_ghz_branch
    assert "sku_transaction_active = 1;" in two_ghz_branch

    five_ghz_region = generator.index("//CountryRegion for A band")
    five_ghz_branch = control_block_body(
        generator, "if (is_aband)", five_ghz_region,
    )
    assert 'symlink_sku_file(sku_file, "_5G",' in five_ghz_branch
    assert "sku_transaction_active = 1;" in five_ghz_branch
    assert generator.count("sku_transaction_active = 1;") == 2




    auth_snapshot = function_body(
        source,
        "ralink_config_auth_snapshot_status(int is_aband,",
    )
    auth_snapshot_compact = "".join(auth_snapshot.split())
    gmode_read = 'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_gmode":"rt_gmode",0,&snapshot->gmode)'
    gmode_validation = "ralink_config_gmode_status(snapshot->gmode,is_aband)"
    channel_read = 'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_channel":"rt_channel",0,&snapshot->channel)'
    stream_reads = (
        'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_stream_tx":"rt_stream_tx",1,&snapshot->stream_tx)',
        'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_stream_rx":"rt_stream_rx",1,&snapshot->stream_rx)',
    )
    for read in stream_reads:
        assert read in auth_snapshot_compact
    assert "ralink_config_stream_count_resolve" in policy
    assert "test_stream_count_resolve_preserves_legacy_clamping" in test
    turbo_qam_read = 'ralink_config_snapshot_int_default(&transaction,"rt_turbo_qam",0,&snapshot->turbo_qam)'
    assert turbo_qam_read in auth_snapshot_compact
    turbo_qam_guard = "#if defined (USE_WID_2G) && (USE_WID_2G==7615 || USE_WID_2G==7915)"
    assert turbo_qam_guard in auth_snapshot
    turbo_qam_block = auth_snapshot.split(turbo_qam_guard, 1)[1].split("#endif", 1)[0]
    turbo_qam_block_compact = "".join(turbo_qam_block.split())
    assert "if(status==0&&!is_aband)status=" + turbo_qam_read in turbo_qam_block_compact
    wme_no_ack_read = 'ralink_config_snapshot_text(&transaction,is_aband?"wl_wme_no_ack":"rt_wme_no_ack",snapshot->wme_no_ack,sizeof(snapshot->wme_no_ack))'
    assert wme_no_ack_read in auth_snapshot_compact
    beacon_read = 'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_bcn":"rt_bcn",100,&snapshot->beacon_period)'
    dtim_read = 'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_dtim":"rt_dtim",1,&snapshot->dtim_period)'
    beacon_resolve = "ralink_config_beacon_period_resolve(snapshot->beacon_period,&snapshot->beacon_period)"
    dtim_resolve = "ralink_config_dtim_period_resolve(snapshot->dtim_period,&snapshot->dtim_period)"
    assert beacon_read in auth_snapshot_compact
    assert dtim_read in auth_snapshot_compact
    assert beacon_resolve in auth_snapshot_compact
    assert dtim_resolve in auth_snapshot_compact
    assert auth_snapshot_compact.index(beacon_read) < auth_snapshot_compact.index(beacon_resolve)
    assert auth_snapshot_compact.index(dtim_read) < auth_snapshot_compact.index(dtim_resolve)
    assert "test_beacon_period_resolve_preserves_legacy_default_and_range" in test
    assert "test_dtim_period_resolve_preserves_legacy_default_and_range" in test
    preamble_read = 'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_preamble":"rt_preamble",0,&snapshot->tx_preamble)'
    preamble_resolve = "ralink_config_tx_preamble_resolve(snapshot->tx_preamble,&snapshot->tx_preamble)"
    assert preamble_read in auth_snapshot_compact
    assert preamble_resolve in auth_snapshot_compact
    assert "ralink_config_tx_preamble_resolve" in policy
    assert "test_tx_preamble_resolve_preserves_legacy_default_and_range" in test
    rts_read = 'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_rts":"rt_rts",2347,&snapshot->rts_threshold)'
    frag_read = 'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_frag":"rt_frag",2346,&snapshot->frag_threshold)'
    rts_resolve = "ralink_config_rts_threshold_resolve(snapshot->rts_threshold,&snapshot->rts_threshold)"
    frag_resolve = "ralink_config_frag_threshold_resolve(snapshot->frag_threshold,&snapshot->frag_threshold)"
    assert rts_read in auth_snapshot_compact
    assert frag_read in auth_snapshot_compact
    assert rts_resolve in auth_snapshot_compact
    assert frag_resolve in auth_snapshot_compact
    assert auth_snapshot_compact.index(rts_read) < auth_snapshot_compact.index(rts_resolve)
    assert auth_snapshot_compact.index(frag_read) < auth_snapshot_compact.index(frag_resolve)
    assert "test_rts_threshold_resolve_preserves_default_and_range" in test
    assert "test_frag_threshold_resolve_preserves_default_and_range" in test
    toggle_reads = (
        'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_TxBurst":"rt_TxBurst",0,&snapshot->tx_burst)',
        'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_PktAggregate":"rt_PktAggregate",0,&snapshot->pkt_aggregate)',
    )
    toggle_resolves = (
        "ralink_config_nonzero_flag_resolve(snapshot->tx_burst,&snapshot->tx_burst)",
        "ralink_config_nonzero_flag_resolve(snapshot->pkt_aggregate,&snapshot->pkt_aggregate)",
    )
    for item in toggle_reads + toggle_resolves:
        assert item in auth_snapshot_compact
    assert "ralink_config_nonzero_flag_resolve" in policy
    assert "test_nonzero_flag_resolve_preserves_legacy_truthiness" in test
    bg_guard = "status==0&&!is_aband&&"
    assert bg_guard in auth_snapshot_compact
    assert "calc_phy_mode(snapshot->gmode,is_aband)==PHY_11BG_MIXED" in auth_snapshot_compact
    assert "calc_phy_mode(snapshot->gmode,is_aband)==PHY_11BGN_MIXED" in auth_snapshot_compact
    bg_read = 'ralink_config_snapshot_text(&transaction,"rt_gmode_protection",bg_protection_value,sizeof(bg_protection_value))'
    bg_resolve = "ralink_config_bg_protection_resolve(bg_protection_value,&snapshot->bg_protection)"
    assert bg_read in auth_snapshot_compact
    assert bg_resolve in auth_snapshot_compact
    assert "ralink_config_bg_protection_resolve" in policy
    assert "test_bg_protection_resolve_preserves_legacy_mapping" in test
    apsd_read = 'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_APSDCapable":"rt_APSDCapable",0,&snapshot->apsd_capable)'
    apsd_resolve = "ralink_config_apsd_capable_resolve(snapshot->apsd_capable,snapshot->wme,&snapshot->apsd_capable)"
    assert apsd_read in auth_snapshot_compact
    assert apsd_resolve in auth_snapshot_compact
    assert auth_snapshot_compact.index(apsd_read) < auth_snapshot_compact.index(apsd_resolve)
    ht_rdg_read = 'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_HT_RDG":"rt_HT_RDG",0,&snapshot->ht_rdg)'
    ht_rdg_resolve = "ralink_config_nonzero_flag_resolve(snapshot->ht_rdg,&snapshot->ht_rdg)"
    assert ht_rdg_read in auth_snapshot_compact
    assert ht_rdg_resolve in auth_snapshot_compact
    ht_opmode_read = 'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_HT_OpMode":"rt_HT_OpMode",0,&snapshot->ht_opmode)'
    ht_opmode_resolve = "ralink_config_ht_opmode_resolve(snapshot->ht_opmode,ht_opmode_phy_mode_supported,&snapshot->ht_opmode)"
    assert ht_opmode_read in auth_snapshot_compact
    assert ht_opmode_resolve in auth_snapshot_compact
    assert "snapshot_phy_mode=calc_phy_mode(snapshot->gmode,is_aband)" in auth_snapshot_compact
    assert "!is_aband&&snapshot_phy_mode==PHY_11N" in auth_snapshot_compact
    assert "is_aband&&(snapshot_phy_mode==PHY_11N_5G||snapshot_phy_mode==PHY_11VHT_N_MIXED)" in auth_snapshot_compact
    assert "ralink_config_ht_opmode_resolve" in policy
    assert "test_ht_opmode_resolve_preserves_phy_mode_gate" in test
    mpdu_read = 'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_HT_MpduDensity":"rt_HT_MpduDensity",0,&snapshot->ht_mpdu_density)'
    mpdu_resolve = "ralink_config_ht_mpdu_density_resolve(snapshot->ht_mpdu_density,&snapshot->ht_mpdu_density)"
    assert mpdu_read in auth_snapshot_compact
    assert mpdu_resolve in auth_snapshot_compact
    auto_ba_read = 'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_HT_AutoBA":"rt_HT_AutoBA",0,&snapshot->ht_auto_ba)'
    auto_ba_resolve = "ralink_config_nonzero_flag_resolve(snapshot->ht_auto_ba,&snapshot->ht_auto_ba)"
    assert auto_ba_read in auth_snapshot_compact
    assert auto_ba_resolve in auth_snapshot_compact
    assert "ralink_config_ht_mpdu_density_resolve" in policy
    assert "test_ht_mpdu_density_resolve_preserves_legacy_range" in test
    ba_window_read = 'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_HT_BAWinSize":"rt_HT_BAWinSize",0,&snapshot->ht_ba_win_size)'
    ba_window_resolve = "ralink_config_ht_ba_win_size_resolve(snapshot->ht_ba_win_size,&snapshot->ht_ba_win_size)"
    assert ba_window_read in auth_snapshot_compact
    assert ba_window_resolve in auth_snapshot_compact
    assert "ralink_config_ht_ba_win_size_resolve" in policy
    assert "test_ht_ba_win_size_resolve_preserves_legacy_range" in test
    stbc_read = 'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_stbc":"rt_stbc",0,&snapshot->ht_stbc)'
    stbc_resolve = "ralink_config_stbc_resolve(snapshot->ht_stbc,&snapshot->ht_stbc,&snapshot->vht_stbc)"
    assert stbc_read in auth_snapshot_compact
    assert stbc_resolve in auth_snapshot_compact
    assert "ralink_config_stbc_resolve" in policy
    assert "test_stbc_resolve_preserves_ht_and_vht_selector_bits" in test
    ldpc_read = 'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_ldpc":"rt_ldpc",0,&snapshot->ht_ldpc)'
    ldpc_resolve = "ralink_config_ldpc_resolve(snapshot->ht_ldpc,&snapshot->ht_ldpc,&snapshot->vht_ldpc)"
    assert ldpc_read in auth_snapshot_compact
    assert ldpc_resolve in auth_snapshot_compact
    assert "ralink_config_ldpc_resolve" in policy
    assert "test_ldpc_resolve_preserves_ht_and_vht_selector_bits" in test
    ht_extcha_read = 'ralink_config_snapshot_int_default(&transaction,"rt_HT_EXTCHA",0,&snapshot->ht_extcha)'
    assert ht_extcha_read in auth_snapshot_compact
    assert "if(status==0&&!is_aband)status=" + ht_extcha_read in auth_snapshot_compact
    mrate_read = 'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_mrate":"rt_mrate",0,&snapshot->mrate)'
    assert mrate_read in auth_snapshot_compact
    mcs_read = 'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_mcs_mode":"rt_mcs_mode",0,&snapshot->mcs_mode)'
    guest_mcs_read = 'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_guest_mcs_mode":"rt_guest_mcs_mode",0,&snapshot->guest_mcs_mode)'
    assert mcs_read in auth_snapshot_compact
    assert guest_mcs_read in auth_snapshot_compact
    txbf_read = 'ralink_config_snapshot_int_default(&transaction,"wl_txbf",0,&snapshot->txbf)'
    txbf_enable_read = 'ralink_config_snapshot_int_default(&transaction,"wl_txbf_en",0,&snapshot->txbf_en)'
    txbf_resolve = "ralink_config_txbf_resolve(snapshot->txbf,snapshot->txbf_en,&snapshot->txbf_enabled)"
    assert txbf_read in auth_snapshot_compact
    assert txbf_enable_read in auth_snapshot_compact
    assert txbf_resolve in auth_snapshot_compact
    assert "if(status==0&&is_aband)status=" + txbf_read in auth_snapshot_compact
    assert "if(status==0&&is_aband)status=" + txbf_enable_read in auth_snapshot_compact
    assert "if(status==0&&is_aband)status=" + txbf_resolve in auth_snapshot_compact
    assert "ralink_config_txbf_resolve" in policy
    assert "test_txbf_resolve_preserves_both_legacy_gates" in test
    scalar_read = 'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_greenap":"rt_greenap",0,&snapshot->flag_greenap)'
    scalar_resolve = "ralink_config_nonzero_flag_resolve(snapshot->flag_greenap,&snapshot->flag_greenap)"
    assert scalar_read in auth_snapshot_compact
    assert scalar_resolve in auth_snapshot_compact
    assert "test_nonzero_flag_resolve_preserves_legacy_truthiness" in test
    igmp_read = 'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_IgmpSnEnable":"rt_IgmpSnEnable",0,&snapshot->igmp_sn_enable)'
    igmp_resolve = "ralink_config_nonzero_flag_resolve(snapshot->igmp_sn_enable,&snapshot->igmp_sn_enable)"
    mumimo_read = 'ralink_config_snapshot_int_default(&transaction,"wl_mumimo",0,&snapshot->mumimo)'
    mumimo_resolve = "ralink_config_nonzero_flag_resolve(snapshot->mumimo,&snapshot->mumimo)"
    band_steering_read = 'ralink_config_snapshot_int_default(&transaction,"wl_band_steering",0,&snapshot->band_steering)'
    band_steering_resolve = "ralink_config_nonzero_flag_resolve(snapshot->band_steering,&snapshot->band_steering)"
    assert igmp_read in auth_snapshot_compact
    assert igmp_resolve in auth_snapshot_compact
    igmp_guard = "#if defined(USE_IGMP_SNOOP) || defined(USE_RT3352_MII)"
    assert igmp_guard in auth_snapshot
    igmp_block = auth_snapshot.split(igmp_guard, 1)[1].split("#endif", 1)[0]
    igmp_block_compact = "".join(igmp_block.split())
    assert "if(status==0)status=" + igmp_read in igmp_block_compact
    assert "if(status==0)status=" + igmp_resolve in igmp_block_compact
    assert mumimo_read in auth_snapshot_compact
    assert mumimo_resolve in auth_snapshot_compact
    assert band_steering_read in auth_snapshot_compact
    assert band_steering_resolve in auth_snapshot_compact
    five_ghz_guard = "#if defined (USE_WID_5G) && (USE_WID_5G==7615 || USE_WID_5G==7915)"
    assert five_ghz_guard in auth_snapshot
    band_steering_block = auth_snapshot.split(five_ghz_guard, 1)[1].split("#endif", 1)[0]
    band_steering_block_compact = "".join(band_steering_block.split())
    assert "if(status==0&&is_aband)status=" + mumimo_read in band_steering_block_compact
    assert "if(status==0&&is_aband)status=" + mumimo_resolve in band_steering_block_compact
    assert "if(status==0&&is_aband)status=" + band_steering_read in band_steering_block_compact
    assert "if(status==0&&is_aband)status=" + band_steering_resolve in band_steering_block_compact
    band_steering_output_start = generator.index("/* 5g bandsteering configs */")
    band_steering_output_end = generator.index("#if defined(BOARD_HAS_5G_11AX)", band_steering_output_start)
    band_steering_output = generator[band_steering_output_start:band_steering_output_end]
    assert "auth_snapshot.band_steering" in band_steering_output
    assert "nvram_wlan_get_int" not in band_steering_output
    assert generator_compact.count("auth_snapshot.band_steering") == 1
    assert "ralink_config_apsd_capable_resolve" in policy
    assert "test_apsd_capable_resolve_preserves_wme_gate" in test
    pmf_required_read = 'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_pmf":"rt_pmf",0,&snapshot->pmf_required)'
    pmf_sha256_read = 'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_pmfsha256":"rt_pmfsha256",0,&snapshot->pmf_sha256)'
    ht_bw_read = 'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_HT_BW":"rt_HT_BW",0,&snapshot->ht_bw)'
    ht_bw_validation = "ralink_config_ht_bw_status(snapshot->ht_bw,is_aband)"
    boolean_reads = (
        'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_wme":"rt_wme",0,&snapshot->wme)',
        'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_HT_AMSDU":"rt_HT_AMSDU",0,&snapshot->ht_amsdu)',
        'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_HT_80211KV":"rt_HT_80211KV",0,&snapshot->ht_80211kv)',
        'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_HT_80211R":"rt_HT_80211R",0,&snapshot->ht_80211r)',
    )
    boolean_validations = (
        "ralink_config_bool_value_status(snapshot->wme)",
        "ralink_config_bool_value_status(snapshot->ht_amsdu)",
        "ralink_config_bool_value_status(snapshot->ht_80211kv)",
        "ralink_config_bool_value_status(snapshot->ht_80211r)",
    )
    for read in boolean_reads:
        assert read in auth_snapshot_compact
    for validation in boolean_validations:
        assert validation in auth_snapshot_compact
    assert gmode_read in auth_snapshot_compact
    assert ht_bw_read in auth_snapshot_compact
    assert ht_bw_validation in auth_snapshot_compact
    assert "test_ht_bandwidth_matches_band_specific_wireless_ui_options" in test
    assert "ralink_config_ht_bw_status" in policy
    assert gmode_validation in auth_snapshot_compact
    assert channel_read in auth_snapshot_compact
    assert pmf_required_read in auth_snapshot_compact
    assert pmf_sha256_read in auth_snapshot_compact
    assert "ralink_config_bool_value_status(snapshot->pmf_required)" in auth_snapshot_compact
    assert "ralink_config_bool_value_status(snapshot->pmf_sha256)" in auth_snapshot_compact
    assert auth_snapshot_compact.index(gmode_read) < auth_snapshot_compact.index(gmode_validation)
    assert "test_gmode_matches_band_specific_wireless_ui_options" in test
    assert "ralink_config_gmode_status" in policy
    main_auth_validation = "ralink_config_auth_selector_status(snapshot->auth_mode,snapshot->wpa_mode,snapshot->wep_x,snapshot->crypto)"
    guest_auth_validation = "ralink_config_guest_auth_selector_status(snapshot->guest_auth_mode,snapshot->guest_wpa_mode,snapshot->guest_crypto)"
    assert main_auth_validation in auth_snapshot_compact
    assert guest_auth_validation in auth_snapshot_compact
    assert auth_snapshot_compact.index(main_auth_validation) < auth_snapshot_compact.index("nvram_transaction_end")
    assert auth_snapshot_compact.index(guest_auth_validation) < auth_snapshot_compact.index("nvram_transaction_end")
    assert "test_main_auth_selector_rejects_unknown_or_weaker_fallbacks" in test
    assert "test_guest_auth_selector_rejects_unknown_or_weaker_fallbacks" in test
    assert "ralink_config_crypto_status" in policy
    assert "ralink_config_snapshot_apcli_status(&transaction,is_aband,snapshot)" in auth_snapshot_compact
    mode_read = 'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_mode_x":"rt_mode_x",0,&snapshot->mode_x)'
    apply_read = 'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_wdsapply_x":"rt_wdsapply_x",0,&snapshot->wds_apply)'
    assert mode_read in auth_snapshot_compact
    assert apply_read in auth_snapshot_compact
    assert auth_snapshot_compact.index(mode_read) < auth_snapshot_compact.index(apply_read)
    assert "ralink_config_wds_peer_list_required(snapshot->mode_x,snapshot->wds_apply,&wds_list_required)" in auth_snapshot_compact
    assert auth_snapshot_compact.index(apply_read) < auth_snapshot_compact.index("ralink_config_wds_peer_list_required")
    assert "if(status==0&&wds_list_required)status=ralink_config_wds_snapshot_list(&transaction,is_aband,snapshot)" in auth_snapshot_compact
    gtk_read = 'ralink_config_snapshot_int_default(&transaction,is_aband?"wl_wpa_gtk_rekey":"rt_wpa_gtk_rekey",3600,&snapshot->gtk_rekey)'
    gtk_validation = "ralink_config_gtk_rekey_status(snapshot->gtk_rekey)"
    assert gtk_read in auth_snapshot_compact
    assert gtk_validation in auth_snapshot_compact
    assert auth_snapshot_compact.index(gtk_read) < auth_snapshot_compact.index(gtk_validation)
    assert auth_snapshot_compact.index(gtk_validation) < auth_snapshot_compact.index("nvram_transaction_end")
    assert "test_gtk_rekey_interval_matches_wireless_ui_bounds" in test
    assert "ralink_config_gtk_rekey_status" in policy
    assert "ralink_config_wps_pin_status(snapshot->wps_pin)" in auth_snapshot_compact
    assert "ralink_config_snapshot_isolation_status(&transaction,is_aband,snapshot)" in auth_snapshot_compact
    assert auth_snapshot_compact.index("ralink_config_wds_peer_list_required") < auth_snapshot_compact.index("ralink_config_wds_snapshot_list")
    assert "test_wds_peer_list_is_only_required_for_explicit_bridge_modes" in test
    assert auth_snapshot_compact.index("ralink_config_snapshot_apcli_status") < auth_snapshot_compact.index("nvram_transaction_end")
    assert "nvram_transaction_begin(&transaction)" in auth_snapshot_compact
    snapshot_text = function_body(
        source,
        "ralink_config_snapshot_text(struct nvram_transaction *transaction,",
    )
    snapshot_text_compact = "".join(snapshot_text.split())
    assert "nvram_transaction_get(transaction,key,&source)" in snapshot_text_compact
    assert "nvram_transaction_end(&transaction)" in auth_snapshot_compact
    assert "if(status==0&&end_status!=0)status=end_status;" in auth_snapshot_compact
    for key in (
        "wl_auth_mode", "rt_auth_mode", "wl_wpa_mode", "rt_wpa_mode",
        "wl_guest_auth_mode", "rt_guest_auth_mode",
        "wl_guest_wpa_mode", "rt_guest_wpa_mode",
        "wl_wep_x", "rt_wep_x", "wl_crypto", "rt_crypto",
        "wl_guest_crypto", "rt_guest_crypto",
        "wl_wpa_psk", "rt_wpa_psk",
        "wl_guest_wpa_psk", "rt_guest_wpa_psk",
        "wl_ssid", "rt_ssid", "wl_guest_ssid", "rt_guest_ssid",
        "wl_radius_ipaddr", "rt_radius_ipaddr",
        "wl_radius_port", "rt_radius_port",
        "wl_radius_key", "rt_radius_key", "lan_ipaddr_t",
        "wl_wpa_gtk_rekey", "rt_wpa_gtk_rekey",        "wl_mode_x", "rt_mode_x", "wl_wdsapply_x", "rt_wdsapply_x",
        "secret_code",
    ):
        assert key in auth_snapshot, key

    generator_compact = "".join(generator.split())
    snapshot_call = "ralink_config_auth_snapshot_status(is_aband,&auth_snapshot)"
    snapshot_gate = "if(auth_snapshot_status!=0)"
    assert snapshot_call in generator_compact
    assert snapshot_gate in generator_compact
    assert generator_compact.index(snapshot_call) < generator_compact.index(snapshot_gate)
    assert generator_compact.index(snapshot_gate) < generator_compact.index("ralink_config_open_atomic(dat_file")

    auth_start = generator.index("//AuthMode (MBSSID used)")
    auth_end = generator.index("//Wapi", auth_start)
    auth_block = generator[auth_start:auth_end]
    assert "nvram_wlan_get" not in auth_block
    assert "auth_snapshot.auth_mode" in auth_block
    assert "auth_snapshot.wpa_mode" in auth_block
    assert "auth_snapshot.guest_auth_mode" in auth_block
    assert "auth_snapshot.guest_wpa_mode" in auth_block
    assert "auth_snapshot.wep_x" in auth_block
    assert "auth_snapshot.crypto" in auth_block
    assert "auth_snapshot.guest_crypto" in auth_block
    assert "test_nvram_read_status_distinguishes_absence_from_backend_failure" in test

    psk_start = generator.index("//WPAPSK")
    psk_end = generator.index("//DefaultKeyID", psk_start)
    psk_output = generator[psk_start:psk_end]
    psk_output_compact = "".join(psk_output.split())
    assert "auth_snapshot.wpa_psk" in psk_output_compact
    assert "auth_snapshot.guest_wpa_psk" in psk_output_compact
    assert "nvram_wlan_get" not in psk_output
    assert "ralink_config_wpa_psk_auth_status" in policy
    assert "ralink_config_wpa_psk_auth_status(snapshot->auth_mode,snapshot->wpa_psk)" in auth_snapshot_compact
    assert "ralink_config_wpa_psk_auth_status(snapshot->guest_auth_mode,snapshot->guest_wpa_psk)" in auth_snapshot_compact
    assert "test_wpa_psk_snapshot_value_is_bounded_and_line_safe" in test
    assert "test_wpa_psk_auth_mode_requires_ui_valid_credentials" in test
    assert "if(psk_length < 8)" in state_js
    assert "psk_length >= 8 && psk_length <= 63 && !validate_string(psk_obj)" in state_js
    assert "psk_length == 64 && !validate_hex(psk_obj)" in state_js
    ssid_char_validator = function_body(general_js, "function validate_ssidchar(")
    ssid_validator = function_body(general_js, "function validate_string_ssid(")
    assert "ch >= 32 && ch <= 126" in ssid_char_validator
    assert "ch >= 0x4e00 && ch <= 0x9fa5" in ssid_char_validator
    assert "validate_ssidchar(c)" in ssid_validator
    assert "ssid_bytes += (c >= 0x4e00 && c <= 0x9fa5) ? 3 : 1;" in ssid_validator
    assert "ssid_bytes > 32" in ssid_validator
    assert 'alert("<#JS_validSSIDTooLong#>")' in ssid_validator
    assert "validate_string_ssid" in ssid_js_test
    assert '"\\u4e00".repeat(11)' in ssid_js_test
    ssid_dictionary_files = sorted(DICT_DIR.glob("*.dict")) + [DICT_DIR / "EN.footer"]
    assert len(ssid_dictionary_files) == 14
    for dictionary_path in ssid_dictionary_files:
        dictionary_text = dictionary_path.read_text(encoding="utf-8")
        assert dictionary_text.count("JS_validSSIDTooLong=") == 1, str(dictionary_path)
    assert "ralink_config_ssid_status" in policy
    assert "test_ssid_character_policy_matches_browser_ascii_and_cjk_allowlist" in test
    assert "ralink_config_ssid_status(snapshot->ssid)" in auth_snapshot_compact
    assert "ralink_config_ssid_status(snapshot->guest_ssid)" in auth_snapshot_compact
    ssid_start = generator.index('fprintf(fp, "SSID%d=%s')
    ssid_output = generator[ssid_start:ssid_start + 220]
    assert "auth_snapshot.ssid" in ssid_output
    assert "auth_snapshot.guest_ssid" in ssid_output
    assert "nvram_wlan_get" not in ssid_output
    assert "test_ssid_snapshot_value_is_bounded_and_line_safe" in test

    assert "ralink_config_radius_ipaddr_normalize(snapshot->radius_ipaddr,sizeof(snapshot->radius_ipaddr))" in auth_snapshot_compact
    assert "ralink_config_radius_ipaddr_normalize" in policy
    assert "test_radius_ipaddr_normalize_matches_ui_ipv4_rules" in test
    ipv4_parser = function_body(general_js, "function parse_ipv4_addr(")
    ipv4_validator = function_body(general_js, "function validate_ipaddr_final(")
    assert r"var re = /^(\d+)\.(\d+)\.(\d+)\.(\d+)$/" in ipv4_parser
    assert "ip4[0] < 256 && ip4[1] < 256 && ip4[2] < 256 && ip4[3] < 256" in ipv4_parser
    assert "v == 'radius_ipaddr'" in ipv4_validator
    assert "ip4[0] == 255 || ip4[0] == 0 || ip4[0] == 224" in ipv4_validator
    assert "validate_ipaddr_final(document.form.wl_radius_ipaddr, 'radius_ipaddr')" in radius_5g_asp
    assert "validate_ipaddr_final(document.form.rt_radius_ipaddr, 'radius_ipaddr')" in radius_2g_asp
    assert "ralink_config_radius_port_status(snapshot->radius_port)" in auth_snapshot_compact
    assert "ralink_config_radius_key_status(snapshot->radius_key)" in auth_snapshot_compact
    assert "ralink_config_radius_key_status" in policy
    assert "test_radius_key_status_matches_ui_printable_string_rules" in test
    assert "validate_string(document.form.wl_radius_key)" in radius_5g_asp
    assert "validate_string(document.form.rt_radius_key)" in radius_2g_asp
    own_ip_gate = (
        'if(status==0&&(!strcmp(snapshot->auth_mode,"wpa")||'
        '!strcmp(snapshot->auth_mode,"wpa2")||!strcmp(snapshot->auth_mode,"radius")))'
    )
    own_ip_read = (
        'ralink_config_snapshot_text(&transaction,"lan_ipaddr_t",'
        'snapshot->own_ip_addr,sizeof(snapshot->own_ip_addr))'
    )
    own_ip_validate = (
        'ralink_config_lan_ipaddr_normalize(snapshot->own_ip_addr,'
        'sizeof(snapshot->own_ip_addr))'
    )
    assert own_ip_gate in auth_snapshot_compact
    assert own_ip_read in auth_snapshot_compact
    assert own_ip_validate in auth_snapshot_compact
    assert auth_snapshot_compact.index(own_ip_gate) < auth_snapshot_compact.index(own_ip_read)
    assert auth_snapshot_compact.index(own_ip_read) < auth_snapshot_compact.index(own_ip_validate)
    assert "ralink_config_lan_ipaddr_normalize" in policy
    assert "test_lan_ipaddr_normalize_matches_ui_unicast_rules" in test
    lan_validator = function_body(lan_asp, "function valid_LAN_IP(")
    for address in ("127.0.0.0", "1.0.0.0", "126.255.255.255", "128.0.0.0", "255.255.255.255"):
        assert f'inet_network("{address}")' in lan_validator
    lan_form = function_body(lan_asp, "function validForm(")
    lan_form_compact = "".join(lan_form.split())
    assert "validate_ipaddr_final(addr_obj,'lan_ipaddr')" in lan_form_compact
    assert "valid_LAN_IP(addr_obj)" in lan_form_compact
    ipv4_validator_compact = "".join(ipv4_validator.split())
    assert "v=='lan_ipaddr'" in ipv4_validator_compact
    assert "ip4[0]==255||ip4[0]==0||ip4[0]==127||ip4[0]==224" in ipv4_validator_compact
    radius_start = generator.index("// RADIUS")
    radius_end = generator.index("//WiFiTest", radius_start)
    radius_output = generator[radius_start:radius_end]
    assert "auth_snapshot.own_ip_addr" in radius_output
    assert "auth_snapshot.radius_ipaddr" in radius_output
    assert "auth_snapshot.radius_port" in radius_output
    assert "auth_snapshot.radius_key" in radius_output
    assert "nvram_wlan_get" not in radius_output
    assert "nvram_safe_get" not in radius_output
    assert "test_radius_port_bounds_preserve_valid_legacy_range" in test

    apcli_snapshot = function_body(
        source,
        "ralink_config_snapshot_apcli_status(struct nvram_transaction *transaction,",
    )
    apcli_snapshot_compact = "".join(apcli_snapshot.split())
    for key in (
        "wl_sta_ssid", "rt_sta_ssid",
        "wl_sta_auth_mode", "rt_sta_auth_mode",
        "wl_sta_wpa_mode", "rt_sta_wpa_mode",
        "wl_sta_crypto", "rt_sta_crypto",
        "wl_sta_wpa_psk", "rt_sta_wpa_psk",
    ):
        assert key in apcli_snapshot, key
    assert "ralink_config_ssid_status(snapshot->sta_ssid)" in apcli_snapshot_compact
    empty_ssid_gate = "if(status==0&&!snapshot->sta_ssid[0])return0;"
    sta_auth_read = 'ralink_config_snapshot_text(transaction,is_aband?"wl_sta_auth_mode":"rt_sta_auth_mode",snapshot->sta_auth_mode,sizeof(snapshot->sta_auth_mode))'
    assert empty_ssid_gate in apcli_snapshot_compact
    assert apcli_snapshot_compact.index("ralink_config_ssid_status(snapshot->sta_ssid)") < apcli_snapshot_compact.index(empty_ssid_gate)
    assert apcli_snapshot_compact.index(empty_ssid_gate) < apcli_snapshot_compact.index(sta_auth_read)
    assert "ralink_config_wpa_psk_auth_status(snapshot->sta_auth_mode,snapshot->sta_wpa_psk)" in apcli_snapshot_compact
    assert "ralink_config_apcli_auth_selector_status(snapshot->sta_auth_mode,snapshot->sta_wpa_mode,snapshot->sta_crypto)" in apcli_snapshot_compact
    assert 'is_aband?"wl_sta_wpa_mode":"rt_sta_wpa_mode"' in apcli_snapshot_compact
    auto_snapshot = function_body(
        source,
        "ralink_config_snapshot_apcli_auto_status(",
    )
    auto_snapshot_compact = "".join(auto_snapshot.split())
    assert 'is_aband?"wl_sta_auto":"rt_sta_auto"' in auto_snapshot_compact
    assert "ralink_config_bool_value_status(snapshot->sta_auto)" in auto_snapshot_compact
    assert "ralink_config_snapshot_apcli_auto_status(&transaction,is_aband,snapshot)" in auth_snapshot_compact
    assert "auth_snapshot.sta_auto" in generator
    assert "get_apcli_sta_auto(is_aband)" not in generator
    assert "test_apcli_auth_selector_rejects_unrecognized_fallbacks" in test
    apcli_call = "ralink_config_snapshot_apcli_status(&transaction,is_aband,snapshot)"
    assert apcli_call in auth_snapshot_compact
    assert auth_snapshot_compact.index("snapshot->mode_x") < auth_snapshot_compact.index(apcli_call)
    assert "if(status==0&&(snapshot->mode_x==3||snapshot->mode_x==4))status=" + apcli_call in auth_snapshot_compact
    apcli_start = generator.index("//ApCliEnable")
    apcli_end = generator.index('fprintf(fp, "ApCliDefaultKeyID', apcli_start)
    apcli_output = generator[apcli_start:apcli_end]
    for value in ("sta_ssid", "sta_auth_mode", "sta_wpa_mode", "sta_crypto", "sta_wpa_psk"):
        assert f"auth_snapshot.{value}" in apcli_output
    assert "nvram_wlan_get" not in apcli_output
    assert "nvram_safe_get" not in apcli_output

    wds_snapshot = function_body(
        source,
        "ralink_config_wds_snapshot_list(struct nvram_transaction *transaction,",
    )
    wds_snapshot_compact = "".join(wds_snapshot.split())
    assert 'is_aband?"wl_wdsnum_x":"rt_wdsnum_x"' in wds_snapshot_compact
    assert "ralink_config_wds_count_status(snapshot->wds_count)" in wds_snapshot_compact
    assert "test_wireless_mode_selectors_are_bounded" in test
    assert "ralink_config_snapshot_text(transaction,key,raw,sizeof(raw))" in wds_snapshot_compact
    assert "ralink_config_acl_mac_format(" in wds_snapshot_compact
    assert "ralink_config_acl_list_append(" in wds_snapshot_compact
    wds_start = generator.index("//WdsList")
    wds_end = generator.index("//WdsKey", wds_start)
    wds_output = generator[wds_start:wds_end]
    assert "auth_snapshot.wds_list" in wds_output
    assert "auth_snapshot.mode_x" in generator
    assert "auth_snapshot.wds_apply" in generator
    assert "auth_snapshot.wps_pin" in generator
    isolation_snapshot = function_body(
        source,
        "ralink_config_snapshot_isolation_status(",
    )
    for key in (
        "wl_ap_isolate", "rt_ap_isolate",
        "wl_guest_ap_isolate", "rt_guest_ap_isolate",
        "wl_guest_lan_isolate", "rt_guest_lan_isolate",
        "wl_closed", "rt_closed", "wl_guest_closed", "rt_guest_closed",
    ):
        assert key in isolation_snapshot, key
    isolation_snapshot_compact = "".join(isolation_snapshot.split())
    for field in ("ap_isolate", "guest_ap_isolate", "guest_lan_isolate", "closed", "guest_closed"):
        assert f"ralink_config_bool_value_status(snapshot->{field})" in isolation_snapshot_compact
    assert "test_boolean_access_policy_rejects_non_boolean_values" in test
    isolation_start = generator.index("//NoForwarding")
    isolation_end = generator.index("//ShortSlot", isolation_start)
    isolation_output = generator[isolation_start:isolation_end]
    for field in ("ap_isolate", "guest_ap_isolate", "guest_lan_isolate", "closed", "guest_closed"):
        assert f"auth_snapshot.{field}" in isolation_output
    assert "nvram_wlan_get_int" not in isolation_output
    assert 'nvram_safe_get("secret_code")' not in generator
    assert "test_wps_pin_snapshot_value_accepts_only_valid_factory_pins" in test
    assert 'nvram_wlan_get_int(is_aband,"mode_x")' not in generator_compact
    assert 'nvram_wlan_get_int(is_aband,"wdsapply_x")' not in generator_compact
    assert "nvram_wlan_get" not in wds_output
    assert "mac_conv(" not in wds_output
    assert "test_wds_peer_count_is_bounded_by_web_ui_capacity" in test

    gtk_snapshot = function_body(
        source,
        "ralink_config_snapshot_int_default(struct nvram_transaction *transaction,",
    )
    gtk_snapshot_compact = "".join(gtk_snapshot.split())
    assert "wireless_radio_nvram_int_status(1,0,text,default_value,value)" in gtk_snapshot_compact
    assert "auth_snapshot.gtk_rekey" in generator
    rekey_start = generator.index("//RekeyInterval")
    rekey_end = generator.index("//PMKCachePeriod", rekey_start)
    rekey_output = generator[rekey_start:rekey_end]
    assert "auth_snapshot.gtk_rekey" in rekey_output
    assert "nvram_wlan_get_int" not in rekey_output
    assert "test_gtk_rekey_missing_value_keeps_3600_default" in wireless_test


    assert "rt_country_code" in auth_snapshot
    assert "wl_country_code" in auth_snapshot
    txpower_snapshot = function_body(
        source,
        "ralink_config_snapshot_txpower_status(",
    )
    txpower_snapshot_compact = "".join(txpower_snapshot.split())
    assert 'is_aband?"wl_TxPower":"rt_TxPower"' in txpower_snapshot_compact
    assert "nvram_transaction_get(transaction,key,&source)" in txpower_snapshot_compact
    assert "wireless_txpower_nvram_resolve(read_result,read_errno,source,tx_power)" in txpower_snapshot_compact
    assert "auth_snapshot.tx_power" in generator
    assert 'nvram_wlan_get_int(is_aband,"TxPower")' not in generator_compact

    country_region_start = generator.index("//CountryRegion")
    country_region_end = generator.index("//ChannelGeography", country_region_start)
    country_region_block = generator[country_region_start:country_region_end]
    assert "auth_snapshot.country_code_2g" in country_region_block
    assert "auth_snapshot.country_code_5g" in country_region_block
    assert 'nvram_wlan_get(0,"country_code")' not in "".join(country_region_block.split())
    assert 'nvram_wlan_get(1,"country_code")' not in "".join(country_region_block.split())
    assert 'nvram_wlan_get(is_aband,"country_code")' not in "".join(country_region_block.split())


    assert "wl_macmode" in auth_snapshot and "rt_macmode" in auth_snapshot
    assert "MAX_NUMBER_OF_MAC" in auth_snapshot
    assert "ralink_config_acl_policy_resolve" in auth_snapshot
    assert "ralink_config_acl_metadata_resolve" in auth_snapshot
    assert "ralink_config_acl_snapshot_list" in auth_snapshot

    acl_snapshot = function_body(
        source,
        "ralink_config_acl_snapshot_list(struct nvram_transaction *transaction,",
    )
    acl_snapshot_compact = "".join(acl_snapshot.split())
    assert "ralink_config_snapshot_text(transaction,key,raw,sizeof(raw))" in acl_snapshot_compact
    assert "ralink_config_acl_mac_format(" in acl_snapshot_compact
    assert "ralink_config_acl_list_append(" in acl_snapshot_compact
    assert "mac_conv(" not in acl_snapshot
    assert "nvram_safe_get" not in acl_snapshot

    acl_start = generator.index("//AccessPolicy0")
    acl_end = generator.index("//AccessPolicy1", acl_start)
    acl_block = generator[acl_start:acl_end]
    acl_compact = "".join(acl_block.split())
    assert "auth_snapshot.access_policy" in acl_compact
    assert "auth_snapshot.mac_list" in acl_compact
    assert "mac_conv(" not in acl_block
    assert "nvram_wlan_get" not in acl_block
    assert "auth_snapshot.guest_macrule==1" in generator_compact
    assert "ralink_config_acl_mac_hex_value" in policy
    assert "test_acl_mac_format_preserves_empty_slot_and_legacy_mac_semantics" in test
    assert "test_acl_mac_format_rejects_non_hex_input" in test
    assert "test_acl_list_append_is_bounded_and_never_truncates" in test

    wep_snapshot = function_body(
        source,
        "ralink_config_snapshot_wep_status(struct nvram_transaction *transaction,",
    )
    wep_snapshot_compact = "".join(wep_snapshot.split())
    assert 'is_aband?"wl_key":"rt_key"' in wep_snapshot_compact
    assert 'is_aband?"wl_key_type":"rt_key_type"' in wep_snapshot_compact
    assert "ralink_config_snapshot_text(transaction,key,snapshot->wep_keys[i],sizeof(snapshot->wep_keys[i]))" in wep_snapshot_compact
    assert "ralink_config_wep_key_value_status(" in wep_snapshot_compact
    assert "ralink_config_wep_key_auth_status(snapshot->wep_x,snapshot->auth_mode,snapshot->wep_keys[snapshot->wep_key_index-1])" in wep_snapshot_compact
    assert "ralink_config_wep_key_auth_status" in policy
    assert "test_wep_key_auth_status_matches_both_band_ui_rules" in test
    for ui_source, ascii64, hex64, ascii128, hex128 in (
        (wireless_js, "key_obj.value.length == 5 && validate_string(key_obj)",
         "key_obj.value.length == 10 && validate_hex(key_obj)",
         "key_obj.value.length == 13 && validate_string(key_obj)",
         "key_obj.value.length == 26 && validate_hex(key_obj)"),
        (wireless_2g_js, "key_obj.value.length == 5 && validate_string(key_obj)",
         "key_obj.value.length == 10 && validate_hex(key_obj)",
         "key_obj.value.length == 13 && validate_string(key_obj)",
         "key_obj.value.length == 26 && validate_hex(key_obj)"),
    ):
        assert ascii64 in ui_source and hex64 in ui_source
        assert ascii128 in ui_source and hex128 in ui_source
    assert "test_wep_key_snapshot_value_is_bounded_and_line_safe" in test

    wep_start = generator.index("//DefaultKeyID")
    wep_end = generator.index('fprintf(fp, "HSCounter=%d\\n", 0);', wep_start)
    wep_block = generator[wep_start:wep_end]
    wep_compact = "".join(wep_block.split())
    assert "auth_snapshot.wep_key_index" in wep_compact
    assert "auth_snapshot.update_wep_key_type" in wep_compact
    assert 'nvram_wlan_set_int_status(is_aband,"key_type",auth_snapshot.wep_key_type)' in wep_compact
    assert "ralink_config_discard_atomic(&fp,temp_path)" in wep_compact
    assert "ralink_config_symlink_transaction_rollback(&sku_transaction)" in wep_compact
    assert "wireless SKU rollback after WEP key type update failure was incomplete" in wep_block
    assert "WEP key read failure" not in wep_block
    key_start = wep_block.index("//Key1Type")
    key_output = wep_block[key_start:]
    assert "auth_snapshot.wep_key_type" in key_output
    for key_index in range(4):
        assert f"auth_snapshot.wep_keys[{key_index}]" in key_output
    assert "nvram_wlan_get" not in key_output
    assert "nvram_safe_get" not in key_output

    wds_start = generator.index("//WdsKey")
    wds_end = generator.index("// RADIUS", wds_start)
    wds_output = generator[wds_start:wds_end]
    assert "auth_snapshot.wep_key_index" in wds_output
    assert "auth_snapshot.wep_keys[i_val - 1]" in wds_output
    assert "auth_snapshot.wpa_psk" in wds_output
    assert "nvram_wlan_get" not in wds_output
    assert "nvram_safe_get" not in wds_output

    mode_read = "ap_mode_status = get_ap_mode_status(&is_ap_mode);"
    mode_resolve = "ralink_config_mii_vlan_enabled_status("
    mode_error = "if (ap_mode_status != 0)"
    open_config = "ralink_config_open_atomic(dat_file"
    sku_update = "symlink_sku_file("
    vlan_gate = "if (mii_vlan_enabled)"

    assert "get_ap_mode()" not in generator, "legacy AP fallback remains in config generator"
    assert mode_read in generator and mode_resolve in generator
    assert mode_error in generator and vlan_gate in generator
    assert generator.index(mode_read) < generator.index(mode_resolve)
    assert generator.index(mode_resolve) < generator.index(mode_error)
    assert generator.index(mode_error) < generator.index(open_config)
    assert generator.index(mode_error) < generator.index(sku_update)
    assert generator.index(mode_error) < generator.index(vlan_gate)
    assert "return mode_status;" in policy
    assert "test_unknown_mode_fails_closed_and_clears_output" in test
    assert "test_router_mode_enables_mii_vlan" in test
    assert "test_ap_mode_omits_mii_router_vlan" in test

    for operation in (
        "RALINK_CONFIG_FILE_CLOSE(fd)",
        "RALINK_CONFIG_FILE_UNLINK(temp_path)",
    ):
        assert operation in open_atomic
    assert open_atomic.count("saved_errno = errno ? errno : EIO;") == 2
    assert open_atomic.count("errno = saved_errno;") == 2
    rollback_transaction = function_body(
        file_helper,
        "ralink_config_symlink_transaction_rollback(",
    )
    commit_transaction = function_body(
        file_helper,
        "ralink_config_symlink_transaction_commit(",
    )
    assert "config_file_sync_parent(transaction->destination)" in rollback_transaction
    assert rollback_transaction.index("transaction->active = 0;") < rollback_transaction.index("config_file_sync_parent(")
    assert "config_file_sync_parent(transaction->destination)" in commit_transaction
    assert commit_transaction.index("transaction->active = 0;") < commit_transaction.index("config_file_sync_parent(")
    assert commit_transaction.index("transaction->published = 0;") < commit_transaction.index("config_file_sync_parent(")
    assert "test_sku_transaction_commit_dirsync_failure_keeps_pair" in file_test
    publish_index = generator.index("ralink_config_publish_atomic(&fp, temp_path, dat_file)")
    commit_index = generator.index("ralink_config_symlink_transaction_commit(&sku_transaction)")
    assert publish_index < commit_index
    commit_return_start = generator.find(
        "return ralink_config_sensitive_clear_return(", commit_index
    )
    assert commit_return_start >= 0
    commit_return_end = generator.find(";", commit_return_start) + 1
    assert commit_return_end > commit_return_start
    commit_failure = generator[commit_index:commit_return_end]
    assert "directory durability is unconfirmed" in commit_failure
    assert "return ralink_config_sensitive_clear_return(" in commit_failure
    assert "sizeof(auth_snapshot), -1" in commit_failure
    assert "ralink_config_symlink_transaction_rollback(" not in commit_failure

    discard_atomic = function_body(
        file_helper,
        "ralink_config_discard_atomic(",
    )
    assert "int saved_errno = errno;" in discard_atomic
    assert "RALINK_CONFIG_FILE_FCLOSE(*stream)" in discard_atomic
    assert "RALINK_CONFIG_FILE_UNLINK(temp_path)" in discard_atomic
    assert "errno = saved_errno;" in discard_atomic
    assert "test_open_cleanup_preserves_primary_errno" in file_test
    assert "ralink_test_fail_fclose = 1;" in file_test
    assert "CHECK(errno == EDOM);" in file_test
    assert "CHECK(errno == EACCES);" in file_test
    assert "CHECK(errno == EMFILE);" in file_test


if __name__ == "__main__":
    main()
