#!/usr/bin/env node
"use strict";

const assert = require("assert");
const fs = require("fs");
const path = require("path");
const vm = require("vm");

const generalPath = path.join(__dirname, "..", "trunk", "user", "www", "n56u_ribbon_fixed", "general.js");
const source = fs.readFileSync(generalPath, "utf8");

function extractFunction(name) {
    const signature = "function " + name + "(";
    const start = source.indexOf(signature);
    assert.notStrictEqual(start, -1, "missing " + signature);
    const opening = source.indexOf("{", start);
    assert.notStrictEqual(opening, -1, "missing function body for " + name);
    let depth = 0;
    for (let index = opening; index < source.length; ++index) {
        if (source[index] === "{")
            ++depth;
        else if (source[index] === "}") {
            --depth;
            if (depth === 0)
                return source.slice(start, index + 1);
        }
    }
    throw new Error("unterminated function: " + name);
}

const alerts = [];
const sandbox = { alert: message => alerts.push(message) };
vm.createContext(sandbox);
vm.runInContext(
    extractFunction("validate_ssidchar") + "\n" + extractFunction("validate_string_ssid"),
    sandbox,
    { filename: generalPath }
);

function validate(value) {
    alerts.length = 0;
    const field = {
        value,
        focused: false,
        selected: false,
        focus() { this.focused = true; },
        select() { this.selected = true; }
    };
    const result = sandbox.validate_string_ssid(field);
    return { result, field, alerts: alerts.slice() };
}

assert.strictEqual(validate("").result, true);
assert.strictEqual(validate("A".repeat(32)).result, true);
assert.strictEqual(validate("\u4e00".repeat(10)).result, true);
assert.strictEqual(validate("A".repeat(29) + "\u4e00").result, true);
assert.strictEqual(validate("A".repeat(32) + "\u4e00").result, false);

const overlongCjk = validate("\u4e00".repeat(11));
assert.strictEqual(overlongCjk.result, false);
assert.strictEqual(overlongCjk.field.value, "");
assert.strictEqual(overlongCjk.field.focused, true);
assert.strictEqual(overlongCjk.field.selected, true);
assert.deepStrictEqual(overlongCjk.alerts, ["<#JS_validSSIDTooLong#>"]);

const overlongMixed = validate("A".repeat(30) + "\u4e00");
assert.strictEqual(overlongMixed.result, false);
assert.deepStrictEqual(overlongMixed.alerts, ["<#JS_validSSIDTooLong#>"]);

const unsupportedUnicode = validate("cafe\u00e9");
assert.strictEqual(unsupportedUnicode.result, false);
assert.deepStrictEqual(unsupportedUnicode.alerts, [
    "<#JS_validSSID1#> \u00e9 <#JS_validSSID2#>"
]);

console.log("SSID UTF-8 byte-length browser regression: PASS");
