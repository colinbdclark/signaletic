// Tests the bindings for the functions that write JSON.
"use strict";

const assert = require("node:assert/strict");
const path = require("node:path");
const {before, beforeEach, test} = require("node:test");

const HEAP_SIZE = 4 * 1024 * 1024;
const TEXT_CAPACITY = 64 * 1024;

let Module;
let sig;
let allocator;
let status;
let buffer;

before(async () => {
    Module = require(path.join(__dirname, "..", "build", "wasm",
        "libsignaletic.js"));
    await new Promise((resolve) => {
        Module.onRuntimeInitialized = resolve;
    });
    sig = new Module.Signaletic();
    allocator = sig.TLSFAllocator_new(HEAP_SIZE);
});

beforeEach(() => {
    status = sig.Status_new(allocator);
    buffer = sig.json_BufferWriter_new(allocator, TEXT_CAPACITY, status);
});

function assertSuccessAndParse() {
    assert.equal(status.result, Module.SIG_RESULT_SUCCESS);

    return JSON.parse(buffer.text);
}

test("json_writeVocabulary writes the library's vocabulary", () => {
    sig.json_writeVocabulary(buffer.writer, sig.dsp.vocabulary(), status);

    const {types} = assertSuccessAndParse();
    assert.deepEqual(types["sig.dsp.mul"], {
        spec: "sig_dsp_Mul_spec",
        inputs: [
            {name: "left", rate: "audio", default: 0},
            {name: "right", rate: "audio", default: 1}
        ],
        outputs: [
            {name: "main", rate: "audio"}
        ]
    });
});

test("json_writeSignal writes one Signal type", () => {
    sig.json_writeSignal(buffer.writer, sig.dsp.Abs_spec(), status);

    assert.deepEqual(assertSuccessAndParse(), {
        name: "sig.dsp.abs",
        inputs: [{name: "source", rate: "audio", default: 0}],
        outputs: [{name: "main", rate: "audio"}]
    });
});

test("the JSON functions write objects, arrays, strings, and numbers", () => {
    const writer = buffer.writer;
    sig.json_beginObject(writer, status);
    sig.json_beginMember(writer, "name", status);
    sig.json_writeString(writer, "caf\u00e9 \"mix\"", status);
    sig.json_beginMember(writer, "gains", status);
    sig.json_beginArray(writer, status);
    sig.json_beginItem(writer, status);
    sig.json_writeFloat(writer, 0.1, status);
    sig.json_endArray(writer, status);
    sig.json_endObject(writer, status);

    assert.deepEqual(assertSuccessAndParse(),
        {name: "caf\u00e9 \"mix\"", gains: [0.1]});
});

test("a full buffer stops the writer with an error", () => {
    const small = sig.json_BufferWriter_new(allocator, 16, status);

    sig.json_writeVocabulary(small.writer, sig.dsp.vocabulary(), status);

    assert.equal(status.result, Module.SIG_ERROR_EXCEEDS_CAPACITY);
    assert.ok(sig.json_hasFailed(small.writer));
    sig.json_BufferWriter_destroy(allocator, small);
});
