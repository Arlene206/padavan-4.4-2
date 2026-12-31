#!/usr/bin/env python3
"""Check that get_eeprom_params never treats a partial MTD read as complete."""

from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/rc/src/common_ex.c"
POLICY = ROOT / "trunk/user/rc/src/eeprom_mtd_read_policy.h"
RC_SOURCE = ROOT / "trunk/user/rc/src/rc.c"
RC_HEADER = ROOT / "trunk/user/rc/src/rc.h"
RALINK_SOURCE = ROOT / "trunk/user/rc/src/ralink.c"
RTUTILS_SOURCE = ROOT / "trunk/user/shared/src/rtutils.c"
WLAN_NVRAM_WRITE_POLICY = ROOT / "trunk/user/shared/src/wlan_nvram_write_policy.h"
MTD_SOURCE = ROOT / "trunk/user/shared/src/flash_mtd.c"
MTD_POLICY = ROOT / "trunk/user/shared/src/flash_mtd_read_status_policy.h"
MTD_BAD_BLOCK_POLICY = ROOT / "trunk/user/shared/src/flash_mtd_bad_block_policy.h"
MTD_TEST = ROOT / "trunk/user/shared/src/tests/flash_mtd_read_status_policy.c"
RALINK_PRIV_HEADER = ROOT / "trunk/user/shared/src/include/ralink_priv.h"
TXBF_DRIVER_SOURCE = ROOT / "trunk/linux-4.4.x/drivers/net/wireless/mediatek/mt76x2/common/cmm_txbf.c"
TXBF_CALIBRATION_SOURCE = ROOT / "trunk/linux-4.4.x/drivers/net/wireless/mediatek/mt76x2/common/cmm_txbf_cal.c"


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    opening = source.index("{", start)
    depth = 0
    for index in range(opening, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[start:index + 1]
    raise AssertionError(f"unterminated function: {signature}")


def main() -> None:
    source = SOURCE.read_text(encoding="utf-8")
    body = function_body(source, "get_eeprom_params(void)")
    nvram_set_temp_checked = function_body(source, "eeprom_nvram_set_temp_checked(")
    country_setter = function_body(source, "eeprom_country_code_nvram_set(")
    country_initializer = function_body(source, "eeprom_initialize_wireless_country_codes(const char *factory_code)")
    policy = POLICY.read_text(encoding="utf-8")
    country_defaults_policy = function_body(policy, "eeprom_country_code_apply_defaults(")
    rc_source = RC_SOURCE.read_text(encoding="utf-8")
    rc_header = RC_HEADER.read_text(encoding="utf-8")
    ralink_source = RALINK_SOURCE.read_text(encoding="utf-8")
    rtutils_source = RTUTILS_SOURCE.read_text(encoding="utf-8")
    wlan_nvram_write_policy = WLAN_NVRAM_WRITE_POLICY.read_text(encoding="utf-8")
    mtd_source = MTD_SOURCE.read_text(encoding="utf-8")
    mtd_policy = MTD_POLICY.read_text(encoding="utf-8")
    mtd_bad_block_policy = MTD_BAD_BLOCK_POLICY.read_text(encoding="utf-8")
    mtd_test = MTD_TEST.read_text(encoding="utf-8")
    ralink_priv = RALINK_PRIV_HEADER.read_text(encoding="utf-8")
    txbf_driver_source = TXBF_DRIVER_SOURCE.read_text(encoding="utf-8")
    txbf_calibration_source = TXBF_CALIBRATION_SOURCE.read_text(encoding="utf-8")
    atomic_file_policy = (RC_SOURCE.parent / "ralink_config_file.h").read_text(encoding="utf-8")
    atomic_file_test = (RC_SOURCE.parent / "tests/ralink_config_file.c").read_text(encoding="utf-8")

    assert '#include "eeprom_mtd_read_policy.h"' in source
    assert "return read_status == 0;" in policy
    assert "return first_status != 0 ? first_status : operation_status;" in policy
    assert "eeprom_factory_mac_valid(buffer)" in body
    assert "eeprom_factory_country_code_valid(country_code)" in body
    assert "eeprom_factory_wps_pin_valid(wps_pin)" in body
    assert "eeprom_factory_country_code_valid(const char *country_code)" in policy
    assert "eeprom_factory_wps_pin_valid(const char *wps_pin)" in policy
    assert "int get_eeprom_params(void);" in rc_header
    assert "int\nget_eeprom_params(void)" in source
    assert '#include "eeprom_mtd_read_policy.h"' in ralink_source
    # flash_mtd_read() reports a complete read only with status 0; positive
    # values can be short reads or seek failures and must not be consumed.
    for signature in (
            "get_wired_mac(int is_wan)",
            "get_wireless_mac(int is_5ghz)",
            "get_wireless_cc(void)",
            "getBootVer(void)",
            "getPIN(void)"):
        caller = function_body(ralink_source, signature)
        compact = "".join(caller.split())
        assert compact.count("flash_mtd_read(") == 1, signature
        assert compact.count("eeprom_mtd_read_complete(flash_mtd_read(") == 1, signature
        guard = compact.index("if(!eeprom_mtd_read_complete(flash_mtd_read(")
        failure_return = compact.index("return-1;", guard)
        assert guard < failure_return, signature
    assert ralink_source.count("flash_mtd_read(") == 5
    for signature in ("get_wired_mac(int is_wan)",
                      "get_wireless_mac(int is_5ghz)"):
        caller = "".join(function_body(ralink_source, signature).split())
        read_at = caller.index("eeprom_mtd_read_complete(flash_mtd_read(")
        valid_at = caller.index("eeprom_factory_mac_valid(buffer)", read_at)
        output_at = caller.index("ether_etoa(buffer,macaddr)", valid_at)
        assert read_at < valid_at < output_at, signature
    for signature in ("set_wired_mac(int is_wan, const char *mac)",
                      "set_wireless_mac(int is_5ghz, const char *mac)"):
        caller = "".join(function_body(ralink_source, signature).split())
        valid_at = caller.index("eeprom_factory_mac_valid(ea)")
        write_at = caller.index("flash_mtd_write(", valid_at)
        assert "if(!mac||!ether_atoe(mac,ea)||!eeprom_factory_mac_valid(ea))" in caller
        assert valid_at < write_at, signature
    # Factory MTD setters must propagate post-write read/validation failures.
    for signature, getter in (
        ("set_wired_mac(int is_wan, const char *mac)", "get_wired_mac(is_wan)"),
        ("set_wireless_mac(int is_5ghz, const char *mac)", "get_wireless_mac(is_5ghz)"),
        ("set_wireless_cc(const char *cc)", "get_wireless_cc()"),
    ):
        caller = "".join(function_body(ralink_source, signature).split())
        write_at = caller.index("write_status=flash_mtd_write(")
        write_guard = caller.index("if(!eeprom_mtd_write_complete(write_status))", write_at)
        write_failure = caller.index("returneeprom_mtd_write_verify_status(write_status,0);", write_guard)
        readback_at = caller.index(f"verify_status={getter};", write_guard)
        status_at = caller.index(
            "status=eeprom_mtd_write_verify_status(write_status,verify_status);",
            readback_at,
        )
        result_guard = caller.index("if(status!=0)", status_at)
        failure_return = caller.index("returnstatus;", result_guard)
        assert write_at < write_guard < write_failure < readback_at < status_at < result_guard < failure_return
        assert caller.index("return0;", failure_return) > failure_return
        assert "Verify " in function_body(ralink_source, signature)
    assert "eeprom_mtd_write_verify_status(int write_status, int verify_status)" in policy
    assert "return write_status != 0 ? write_status : verify_status;" in policy
    assert "eeprom_mtd_write_verify_status(0, -1) == -1" in (
        ROOT / "trunk/user/rc/src/tests/eeprom_mtd_read_policy.c"
    ).read_text()

    country_get = "".join(function_body(ralink_source, "get_wireless_cc(void)").split())
    assert country_get.index("CC[0]==0xff&&CC[1]==0xff") < country_get.index("eeprom_factory_country_code_valid((constchar*)CC)")
    assert country_get.index("eeprom_factory_country_code_valid((constchar*)CC)") < country_get.rindex('printf("EEPROMCC:%s')
    country_set = "".join(function_body(ralink_source, "set_wireless_cc(const char *cc)").split())
    assert "if(!cc)" in country_set and country_set.index("if(!cc)") < country_set.index("strcasecmp(ralink_cc_table[i].cc,cc)")
    pin_get = "".join(function_body(ralink_source, "getPIN(void)").split())
    pin_valid = pin_get.index("eeprom_factory_wps_pin_valid((constchar*)PIN)")
    pin_output = pin_get.index("puts(PIN);", pin_valid)
    assert pin_valid < pin_output
    pin_writer = function_body(ralink_source, "setPIN(const char *pin)")
    pin_writer_compact = "".join(pin_writer.split())
    assert "if(!pin||!pincheck(pin)||pinvalidate(pin)!=0)returnEINVAL;" in pin_writer_compact
    assert "eeprom_mtd_write_complete(flash_mtd_write(" in pin_writer_compact
    write_guard = pin_writer_compact.index("if(!eeprom_mtd_write_complete(flash_mtd_write(")
    write_failure = pin_writer_compact.index("return-1;", write_guard)
    publish_pin = pin_writer_compact.index("memset(PIN,0,sizeof(PIN))", write_failure)
    assert write_guard < write_failure < publish_pin
    assert "Write PIN to EEPROM FAILED!" in pin_writer
    assert "puts(PIN);" in pin_writer and pin_writer_compact.index("puts(PIN);") > publish_pin
    assert "return0;" in pin_writer_compact[pin_writer_compact.index("puts(PIN);"):]

    # Every required factory NVRAM value must preserve its setter errno
    # before another independent write can overwrite the process errno.
    assert body.count("eeprom_record_first_status(") == 10
    assert body.count("eeprom_nvram_set_temp_checked(") == 9
    assert body.count("if (nvram_write_status != 0)") == 4
    assert "eeprom_nvram_set_temp_status" in policy
    assert "eeprom_nvram_write_status" in policy
    assert nvram_set_temp_checked.count("nvram_set_temp(") == 1
    assert "result = nvram_set_temp(name, value);" in nvram_set_temp_checked
    assert "return eeprom_nvram_set_temp_status(result, errno);" in nvram_set_temp_checked
    body_compact = "".join(body.split())
    mac_setters = (
        'eeprom_nvram_set_temp_checked("il0macaddr",macaddr_lan)',
        'eeprom_nvram_set_temp_checked("il1macaddr",macaddr_wan)',
        'eeprom_nvram_set_temp_checked("wl_macaddr",macaddr_wl)',
        'eeprom_nvram_set_temp_checked("rt_macaddr",macaddr_rt)',
    )
    mac_positions = [body_compact.index(token) for token in mac_setters]
    mac_failure = body_compact.index("if(nvram_write_status!=0)", mac_positions[-1])
    country_publish = body_compact.index("eeprom_initialize_wireless_country_codes(country_code)")
    regspec_set = body_compact.index('eeprom_nvram_set_temp_checked("regspec_code",regspec_code)')
    secret_set = body_compact.index('eeprom_nvram_set_temp_checked("secret_code",wps_pin)')
    required_write_failure = body_compact.index("if(nvram_write_status!=0)", secret_set)
    required_write_return = body_compact.index("returnnvram_write_status;", required_write_failure)
    productid_set = body_compact.index('eeprom_nvram_set_temp_checked("productid",trim_r(productid))')
    firmver_set = body_compact.index('eeprom_nvram_set_temp_checked("firmver",trim_r(fwver))')
    firmver_sub_set = body_compact.index('eeprom_nvram_set_temp_checked("firmver_sub",trim_r(fwver_sub))')
    metadata_failure = body_compact.index("if(nvram_write_status!=0)", firmver_sub_set)
    metadata_return = body_compact.index("returnnvram_write_status;", metadata_failure)
    assert mac_positions == sorted(mac_positions)
    assert mac_positions[-1] < mac_failure < country_publish < regspec_set < secret_set
    assert secret_set < required_write_failure < required_write_return
    assert productid_set < firmver_set < firmver_sub_set < metadata_failure < metadata_return
    assert 'nvram_set_temp("productid","unknown")' not in body_compact
    assert 'nvram_set_temp("firmver","unknown")' not in body_compact
    assert "cannot publish factory wireless regulatory/WPS settings" in body
    assert "cannot publish firmware identity NVRAM settings" in body
    nvram_write_tests = (ROOT / "trunk/user/rc/src/tests/eeprom_mtd_read_policy.c").read_text()
    assert "test_factory_nvram_required_writes_fail_closed" in nvram_write_tests
    assert "eeprom_nvram_set_temp_status(17, EACCES) == 17" in nvram_write_tests
    assert "eeprom_nvram_set_temp_status(-1, EACCES)" in nvram_write_tests
    assert "eeprom_nvram_set_temp_status(-1, ENOSPC)" in nvram_write_tests
    assert 'nvram_wlan_get(0, "country_code")' not in body
    assert 'nvram_wlan_get(1, "country_code")' not in body
    assert 'nvram_wlan_set(0, "country_code", country_code)' not in body
    assert 'nvram_wlan_set(1, "country_code", country_code)' not in body
    assert 'eeprom_initialize_wireless_country_codes(country_code)' in body
    country_initializer_compact = "".join(country_initializer.split())
    country_setter_compact = "".join(country_setter.split())
    country_defaults_compact = "".join(country_defaults_policy.split())
    for token in ("nvram_transaction_begin(", "nvram_transaction_get(",
                  "nvram_transaction_end(", "eeprom_factory_country_code_needs_default(",
                  "eeprom_country_code_apply_defaults("):
        assert token in country_initializer, token
    assert "nvram_transaction_set(" not in country_initializer
    assert "errno=0;" in country_setter_compact
    assert "result=nvram_transaction_set(transaction,name,value,0);" in country_setter_compact
    assert "saved_errno=errno;" in country_setter_compact
    assert "returneeprom_nvram_write_status(result,saved_errno);" in country_setter_compact
    assert country_initializer_compact.index('"rt_country_code"') < country_initializer_compact.index('"wl_country_code"')
    assert country_initializer_compact.index("rt_original=rt_value!=NULL?\"\":NULL;") < country_initializer_compact.index('"wl_country_code"')
    assert country_initializer_compact.index("wl_original=wl_value!=NULL?\"\":NULL;") < country_initializer_compact.index("eeprom_country_code_apply_defaults(")
    assert "if(rollback_status!=0)" in country_initializer_compact
    assert "wireless country-code rollback incomplete" in country_initializer
    assert "primary_status=%d rollback_status=%d" in country_initializer
    assert country_defaults_compact.index('"rt_country_code",factory_code') < country_defaults_compact.index('"wl_country_code",factory_code')
    assert country_defaults_compact.index('"wl_country_code",wl_original') < country_defaults_compact.index('"rt_country_code",rt_original')
    assert "rt_attempted=1;" in country_defaults_compact
    assert "wl_attempted=1;" in country_defaults_compact
    assert "test_country_code_default_pair_rolls_back_partial_writes" in (ROOT / "trunk/user/rc/src/tests/eeprom_mtd_read_policy.c").read_text()
    assert "test_country_code_default_requires_confirmed_absence_or_empty_value" in (ROOT / "trunk/user/rc/src/tests/eeprom_mtd_read_policy.c").read_text()
    call_at = rc_source.index("eeprom_params_status = get_eeprom_params();")
    fail_at = rc_source.index("if (eeprom_params_status != 0)", call_at)
    wireless_at = rc_source.index("gen_ralink_config_2g(0)", call_at)
    assert call_at < fail_at < wireless_at
    assert "return INIT_ROUTER_RESULT_FATAL;" in rc_source[fail_at:wireless_at]

    # The iNIC EEPROM copy is required factory data: never truncate its
    # last-known-good image or silently ignore incomplete publication.
    assert '#include "ralink_config_file.h"' in source
    assert body.count("ralink_config_write_atomic(") == 1
    assert '"/etc/Wireless/iNIC/iNIC_e2p.bin", eeprom, sizeof(eeprom)' in body
    assert "if (inic_eeprom_status != 0)" in body
    assert "return inic_eeprom_status;" in body
    assert 'fopen("/etc/Wireless/iNIC/iNIC_e2p.bin", "w")' not in body
    assert "ralink_config_write_atomic(const char *path" in atomic_file_policy
    assert "written != data_size || ferror(stream)" in atomic_file_policy
    assert "ralink_config_publish_atomic(&stream, temp_path, path)" in atomic_file_policy
    for token in ("test_atomic_binary_write_preserves_mode_and_bytes",
                  "test_atomic_binary_short_write_preserves_previous",
                  "test_atomic_binary_rename_failure_preserves_previous"):
        assert token in atomic_file_test

    # Ignore the intentionally disabled boot-version block; all live MTD reads
    # in this function must use the exact-zero completion predicate.
    live_body = re.sub(r"#if 0.*?#endif", "", body, flags=re.DOTALL)
    assert live_body.count("flash_mtd_read(") == 10
    assert live_body.count("eeprom_mtd_read_complete(i_ret)") == 12
    assert "i_ret >= 0" not in live_body
    assert "i_ret < 0" not in live_body

    # The two radio MACs, wired LAN/WAN addresses and optional factory repair
    # writes may only consume or persist bytes from complete reads.
    assert live_body.count(
        "if (eeprom_mtd_read_complete(i_ret) && eeprom_factory_mac_valid(buffer))"
    ) == 2
    assert "if (!eeprom_mtd_read_complete(i_ret) || !eeprom_factory_mac_valid(buffer)) {" in live_body
    assert "if (!eeprom_mtd_read_complete(i_ret) || !eeprom_factory_mac_valid(buffer)" in live_body
    assert live_body.count("if (eeprom_mtd_read_complete(i_ret))") == 3

    # Short factory/header reads use conservative fallbacks. TXBF may be
    # enabled only by complete, non-erased calibration data and its NVRAM
    # publication must be checked before EEPROM initialization can succeed.
    assert live_body.count("if (!eeprom_mtd_read_complete(i_ret))") == 5
    assert "country_code[i] = 0;" not in live_body
    assert "wps_pin[i] = 0;" not in live_body
    txbf = live_body[live_body.index("// TXBF, not used yet"):]
    assert txbf.count(r'dbg("READ TXBF PARA address: Out of scope\n");') == 1
    assert "EEPROM_FACTORY_TXBF_PHASE_DATA_SIZE 14U" in policy
    assert "parameter_count != EEPROM_FACTORY_TXBF_PHASE_DATA_SIZE" in policy
    assert "unsigned char txbf_para[EEPROM_FACTORY_TXBF_PHASE_DATA_SIZE];" in txbf
    txbf_gate = function_body(txbf_driver_source, "rtmp_chk_itxbf_calibration(")
    txbf_calibration = function_body(txbf_calibration_source, "ITxBFGetEEPROM(")
    txbf_phase_response = txbf_calibration[
        txbf_calibration.index("/* Get Phase parameters */"):
        txbf_calibration.index("//PhaseError")]
    assert "ITxBFGetEEPROM(pAd, &phaseParams, 0, 0, 0)" in txbf_gate
    assert "for(i=0; i<7; i++)" in txbf_phase_response
    assert "EEPROM1_ITXBF_CAL_RESPHASE + 2*i" in txbf_phase_response
    assert "andValue &= EE_Value[i];" in txbf_phase_response
    assert "if (andValue == 0xFFFF)" in txbf_phase_response
    assert "EfuseStat = FALSE;" in txbf_phase_response
    ralink_priv_compact = " ".join(ralink_priv.split())
    assert "#if defined (BOARD_RM2100) || defined (BOARD_R2100) #define OFFSET_TXBF_PARA 0x81A0 #else #define OFFSET_TXBF_PARA 0x01A0 #endif" in ralink_priv_compact
    assert "eeprom_factory_txbf_should_enable" in policy
    assert txbf.count("flash_mtd_read(") == 1
    assert "0x81A0" not in txbf
    assert re.search(r"#define\s+OFFSET_TXBF_PARA\s+0x01A0", ralink_priv)
    assert re.search(r"#define\s+OFFSET_TXBF_PARA\s+0x81A0", ralink_priv)
    assert txbf.count("nvram_wlan_set_int_status(") == 1
    assert 'nvram_wlan_set_int_status(1, "txbf_en", txbf_enabled)' in txbf
    assert "nvram_wlan_set_int(" not in live_body
    factory_read = txbf.index("flash_mtd_read(")
    factory_offset = txbf.index("OFFSET_TXBF_PARA")
    calibration_gate = txbf.index("eeprom_factory_txbf_should_enable(")
    publication = txbf.index("nvram_wlan_set_int_status(")
    write_failure = txbf.index("if (i_ret != 0)", publication)
    failure_return = txbf.index("return i_ret;", write_failure)
    assert factory_read < factory_offset < calibration_gate < publication < write_failure < failure_return
    # The factory result is the 5 GHz NVRAM enable gate consumed by the
    # configuration generator; pin the unit-to-prefix mapping end to end.
    txbf_setter = function_body(rtutils_source, "nvram_wlan_set_int_status(")
    assert "wlan_nvram_write_int_status(is_aband, param, value" in txbf_setter
    assert 'is_aband ? "wl" : "rt"' in wlan_nvram_write_policy
    assert 'snprintf(destination, destination_size, "%s_%s"' in wlan_nvram_write_policy

    auth_snapshot = function_body(
        ralink_source, "ralink_config_auth_snapshot_status("
    )
    auth_snapshot_compact = "".join(auth_snapshot.split())
    assert (
        'ralink_config_snapshot_int_default(&transaction,"wl_txbf_en",0,&snapshot->txbf_en)'
        in auth_snapshot_compact
    )
    assert (
        "ralink_config_txbf_resolve(snapshot->txbf,snapshot->txbf_en,&snapshot->txbf_enabled)"
        in auth_snapshot_compact
    )
    txbf_output_start = ralink_source.index("// ITxBfEn")
    txbf_output_end = ralink_source.index("//AccessPolicy0", txbf_output_start)
    txbf_output = "".join(ralink_source[txbf_output_start:txbf_output_end].split())
    assert "auth_snapshot.txbf_enabled" in txbf_output
    assert txbf_output.count("auth_snapshot.txbf_enabled") == 3
    assert 'ITxBfEn=%d\\n' in txbf_output
    assert 'ETxBfEnCond=%d\\n' in txbf_output
    assert 'ITxBfEnCond=%d\\n' in txbf_output
    txbf_tests = (ROOT / "trunk/user/rc/src/tests/eeprom_mtd_read_policy.c").read_text()
    for token in ("test_factory_mac_rejects_multicast_and_zero_addresses",
                  "test_factory_country_code_requires_two_ascii_letters",
                  "test_factory_wps_pin_rejects_any_invalid_digit",
                  "test_factory_txbf_requires_complete_non_erased_calibration"):
        assert token in txbf_tests

    mtd_read = function_body(mtd_source, "flash_mtd_read(const char *mtd_part")
    assert '#include "flash_mtd_read_status_policy.h"' in mtd_source
    assert '#include "process_io_retry_policy.h"' in mtd_source
    assert "flash_mtd_read_seek_status((long)process_io_lseek_set(fd, (off_t)offset))" in mtd_read
    assert "flash_mtd_read_length_status((long)r_len, count)" in mtd_read
    assert "FLASH_MTD_READ_STATUS_CLOSE = -7" in mtd_policy
    assert "FLASH_MTD_WRITE_STATUS_CLOSE = -8" in mtd_policy
    assert "flash_mtd_close_result_status(int operation_status, int close_status" in mtd_policy
    assert "close_status = close(fd);" in mtd_read
    assert "flash_mtd_close_result_status(" in mtd_read
    assert "FLASH_MTD_READ_STATUS_CLOSE" in mtd_read
    assert "operation_errno = errno;" in mtd_read
    assert "errno = flash_mtd_errno_after_cleanup(operation_errno);" in mtd_read
    assert '"%s: failed to close MTD partition %s after read (errno: %d)\\n"' in mtd_read
    assert r'\\n"' not in mtd_read
    write_body = function_body(mtd_source, "flash_mtd_write(")
    write_close = write_body
    assert "close_status = close(fd);" in write_close
    assert "flash_mtd_close_result_status(" in write_close
    assert "FLASH_MTD_WRITE_STATUS_CLOSE" in write_close
    assert "operation_errno = errno;" in write_close
    assert "errno = flash_mtd_errno_after_cleanup(operation_errno);" in write_close
    assert '"%s: close failed for %s after write status %d (errno: %d)\\n"' in write_close
    assert r'\\n"' not in write_close
    assert "test_close_failure_is_reported_without_masking_primary_errors" in mtd_test
    assert "mi.type == MTD_NANDFLASH || mi.type == MTD_MLCNANDFLASH" in mtd_read
    assert "flash_mtd_map_logical_prefix_shift(" in mtd_read
    assert mtd_read.index("flash_mtd_map_logical_prefix_shift(") < mtd_read.index("while (remaining > 0)")
    assert "flash_mtd_map_logical_read_chunk(" in mtd_read
    assert "process_io_lseek_set(fd, (off_t)physical_offset)" in mtd_read
    assert "ret = 3;" not in mtd_read and "ret = 1;" not in mtd_read
    assert "FLASH_MTD_READ_STATUS_SEEK = -5" in mtd_policy
    assert "FLASH_MTD_READ_STATUS_SHORT = -6" in mtd_policy
    assert "return FLASH_MTD_READ_STATUS_INVALID;" in mtd_read
    assert "return FLASH_MTD_READ_STATUS_OPEN;" in mtd_read
    assert "ret = FLASH_MTD_READ_STATUS_RANGE;" in mtd_read
    assert "flash_mtd_read_length_status(32L, 33)" in mtd_test
    assert "flash_mtd_read_seek_status(-1L)" in mtd_test

    prefix_policy = function_body(mtd_bad_block_policy, "flash_mtd_map_logical_prefix_shift(")
    assert "logical_block = 0" in prefix_policy
    assert "flash_mtd_map_good_erase_block(" in prefix_policy

    # NAND reads, writes and post-write verification must share one logical-to-physical
    # mapping or data relocates past a bad block but reads from its old raw offset.
    assert '#include "flash_mtd_bad_block_policy.h"' in mtd_source
    assert "flash_mtd_map_good_erase_block" in mtd_bad_block_policy
    verify_body = function_body(mtd_source, "mtd_verify_mapped_write(")
    assert "flash_mtd_map_logical_prefix_shift(" in write_body
    assert write_body.index("flash_mtd_map_logical_prefix_shift(") < write_body.index("while (cnt > 0)")
    assert "flash_mtd_map_good_erase_block(" in write_body
    assert "ei.start = (unsigned int)physical_block;" in write_body
    write_body_compact = "".join(write_body.split())
    assert "mtd_verify_mapped_write(fd,&mi,(size_t)offset,buf,count)" in write_body_compact
    assert "flash_mtd_map_logical_prefix_shift(" in verify_body
    assert verify_body.index("flash_mtd_map_logical_prefix_shift(") < verify_body.index("while (remaining > 0)")
    assert "flash_mtd_map_logical_read_chunk(" in verify_body
    assert "read_safe(fd, verify, chunk)" in verify_body
    assert "memcmp(verify, expected + expected_offset, chunk)" in verify_body
    assert "flash_mtd_read(mtd_part, offset, tmp, count)" not in write_body
    for marker in (
        "test_bad_blocks_shift_every_following_logical_block",
        "test_bad_block_mapping_fails_when_no_spare_block_remains",
        "test_bad_block_probe_errors_are_not_treated_as_good",
        "test_bad_block_mapping_rejects_invalid_boundaries",
        "test_logical_read_chunks_follow_bad_block_mapping",
        "test_logical_read_chunk_rejects_invalid_ranges_and_no_spare",
        "test_prefix_shift_accounts_for_bad_blocks_before_random_access",
        "test_prefix_shift_counts_multiple_prior_bad_blocks",
        "test_prefix_probe_failure_preserves_shift",
        "test_prefix_shift_rejects_unaligned_target",
    ):
        assert marker in mtd_test, marker

    # Both workflow triggers must run the same source and regression checks.
    workflow = (ROOT / ".github/workflows/eeprom-mtd-read-policy.yml").read_text()
    push_paths, pull_paths = workflow.split("  pull_request:", 1)
    pull_paths = pull_paths.split("\npermissions:", 1)[0]
    for path in ("trunk/user/shared/src/flash_mtd.c",
                 "trunk/user/shared/src/flash_mtd_read_status_policy.h",
                 "trunk/user/shared/src/flash_mtd_bad_block_policy.h",
                 "trunk/user/shared/src/tests/flash_mtd_read_status_policy.c",
                 "trunk/user/rc/src/rc.c", "trunk/user/rc/src/rc.h",
                 "trunk/user/rc/src/ralink.c"):
        assert push_paths.count(path) == 1 and pull_paths.count(path) == 1
    assert "Compile and run shared MTD exact-read and NAND logical read/write mapping regressions" in workflow
    assert "Compile and run atomic EEPROM file publication regression" in workflow
    for path in ("trunk/user/rc/src/ralink_config_file.h",
                 "trunk/user/rc/src/tests/ralink_config_file.c"):
        assert push_paths.count(path) == 1 and pull_paths.count(path) == 1

    for path in ("trunk/user/rc/src/common_ex.c",
                 "trunk/user/shared/src/include/ralink_priv.h",
                 "trunk/linux-4.4.x/drivers/net/wireless/mediatek/mt76x2/common/cmm_txbf.c",
                 "trunk/linux-4.4.x/drivers/net/wireless/mediatek/mt76x2/common/cmm_txbf_cal.c"):
        assert push_paths.count(path) == 1 and pull_paths.count(path) == 1


    # Factory EEPROM/NVRAM errors must survive syslog before get_eeprom_params
    # returns their original status to the router startup gate.
    for diagnostic, status_name in (
        ("cannot initialize factory wireless country codes", "nvram_write_status"),
        ("cannot publish factory wireless regulatory/WPS settings", "nvram_write_status"),
        ("cannot atomically publish factory iNIC EEPROM", "inic_eeprom_status"),
        ("cannot publish firmware identity NVRAM settings", "nvram_write_status"),
        ("cannot publish factory wireless TXBF state", "i_ret"),
    ):
        diagnostic_at = body.index(diagnostic)
        log_at = body.rfind("logmessage(", 0, diagnostic_at)
        errno_before = body.rfind("errno = " + status_name + ";", 0, log_at)
        errno_after = body.index("errno = " + status_name + ";", diagnostic_at)
        return_at = body.index("return " + status_name + ";", errno_after)
        assert errno_before >= 0, diagnostic
        assert log_at < diagnostic_at < errno_after < return_at, diagnostic


    # RWFS mount and teardown return errno-style statuses. Restore the primary
    # cause after diagnostics and cleanup, before returning to PID 1/shutdown.
    mount_body = function_body(source, "mount_rwfs_partition(void)")
    for diagnostic, status_name in (
        ("cannot read configured RWFS mount policy", "mount_status"),
        ("cannot identify configured RWFS MTD partition", "mtd_lookup_status"),
        ("cannot mount configured RWFS at %s on MTD%d", "mount_status"),
    ):
        diagnostic_at = mount_body.index(diagnostic)
        log_at = mount_body.rfind("logmessage(", 0, diagnostic_at)
        errno_before = mount_body.rfind("errno = " + status_name + ";", 0, log_at)
        errno_after = mount_body.index("errno = " + status_name + ";", diagnostic_at)
        return_at = mount_body.index("return " + status_name + ";", errno_after)
        assert errno_before >= 0, diagnostic
        assert log_at < diagnostic_at < errno_after < return_at, diagnostic

    umount_body = function_body(source, "umount_rwfs_partition(void)")
    for diagnostic, status_name in (
        ("cannot inspect RWFS mountpoint", "mountpoint_check_status"),
        ("cannot unmount RWFS at %s", "operation_status"),
        ("cannot identify RWFS MTD partition; refusing storage persistence", "mtd_lookup_status"),
        ("cannot verify RWFS UBI attachment on MTD%d", "operation_status"),
        ("cannot verify RWFS UBI detach postcondition on MTD%d", "operation_status"),
    ):
        diagnostic_at = umount_body.index(diagnostic)
        log_at = umount_body.rfind("logmessage(", 0, diagnostic_at)
        errno_before = umount_body.rfind("errno = " + status_name + ";", 0, log_at)
        errno_after = umount_body.index("errno = " + status_name + ";", diagnostic_at)
        return_at = umount_body.index("return " + status_name + ";", errno_after)
        assert errno_before >= 0, diagnostic
        assert log_at < diagnostic_at < errno_after < return_at, diagnostic

    optware_diag = umount_body.index("Optware teardown did not complete")
    optware_log = umount_body.rfind("logmessage(", 0, optware_diag)
    optware_after = umount_body.index("errno = EIO;", optware_diag)
    optware_return = umount_body.index("return EIO;", optware_after)
    assert umount_body.rfind("errno = EIO;", 0, optware_log) >= 0
    assert optware_log < optware_diag < optware_after < optware_return

    detach_diag = umount_body.index("RWFS UBI remains attached or has unknown state")
    detach_log = umount_body.rfind("logmessage(", 0, detach_diag)
    detach_after = umount_body.index("errno = EIO;", detach_diag)
    detach_return = umount_body.index("return EIO;", detach_after)
    assert umount_body.rfind("errno = EIO;", 0, detach_log) >= 0
    assert detach_log < detach_diag < detach_after < detach_return

    print("shared MTD exact-read and NAND logical read/write bad-block mapping contracts: PASS")


if __name__ == "__main__":
    main()
