// Tests the bindings for Signal specifications, and for the functions that
// find a Signal's inputs, parameters, and outputs by name.
"use strict";

const assert = require("node:assert/strict");
const path = require("node:path");
const {before, beforeEach, test} = require("node:test");

const HEAP_SIZE = 4 * 1024 * 1024;

let Module;
let sig;
let allocator;
let audioSettings;
let context;
let status;

before(async () => {
    Module = require(path.join(__dirname, "..", "build", "wasm",
        "libsignaletic.js"));
    await new Promise((resolve) => {
        Module.onRuntimeInitialized = resolve;
    });
    sig = new Module.Signaletic();
    allocator = sig.TLSFAllocator_new(HEAP_SIZE);
    audioSettings = sig.AudioSettings_new(allocator);
    context = sig.SignalContext_new(allocator, audioSettings);
});

beforeEach(() => {
    status = sig.Status_new(allocator);
});

// Creates a Signal from a specification, and returns it as an object of the
// given type.
function newSignal(spec, type) {
    const pointer = sig.spec_newSignal(allocator, context, spec, status);
    assert.equal(status.result, Module.SIG_RESULT_SUCCESS);

    return Module.wrapPointer(pointer, type);
}

function newBlock(value) {
    return sig.AudioBlock_newWithValue(allocator, audioSettings, value);
}

function firstSample(block) {
    return Module.HEAPF32[block / Float32Array.BYTES_PER_ELEMENT];
}

test("Signals created from specifications are connected by name", () => {
    const mul = newSignal(sig.dsp.Mul_spec(), Module.sig_dsp_BinaryOp);
    const div = newSignal(sig.dsp.Div_spec(), Module.sig_dsp_BinaryOp);
    mul.inputs.left = newBlock(6);
    mul.inputs.right = newBlock(3);
    div.inputs.right = newBlock(2);

    sig.dsp.Signal_connect(mul, "main", div, "left", status);

    assert.equal(status.result, Module.SIG_RESULT_SUCCESS);
    sig.dsp.Mul_generate(mul);
    sig.dsp.Div_generate(div);
    assert.equal(firstSample(div.outputs.main), 9);
});

test("a parameter is set by name", () => {
    const gate = newSignal(sig.dsp.TimedGate_spec(),
        Module.sig_dsp_TimedGate);

    sig.dsp.Signal_set(gate, "resetOnTrigger", 1, status);

    assert.equal(status.result, Module.SIG_RESULT_SUCCESS);
    assert.equal(gate.parameters.resetOnTrigger, 1);
    assert.equal(gate.parameters.bipolar, 0);
});

test("a name that is not in the specification is reported", () => {
    const dust = newSignal(sig.dsp.Dust_spec(), Module.sig_dsp_Dust);
    const gate = newSignal(sig.dsp.TimedGate_spec(),
        Module.sig_dsp_TimedGate);

    sig.dsp.Signal_set(dust, "missing", 1, status);
    assert.equal(status.result, Module.SIG_ERROR_NAME_NOT_FOUND);

    status = sig.Status_new(allocator);
    sig.dsp.Signal_connect(dust, "main", gate, "missing", status);
    assert.equal(status.result, Module.SIG_ERROR_NAME_NOT_FOUND);
});

test("spec_initSignal restores a Signal's defaults", () => {
    const dust = newSignal(sig.dsp.Dust_spec(), Module.sig_dsp_Dust);
    dust.parameters.bipolar = 1;

    sig.spec_initSignal(dust, context, sig.dsp.Dust_spec());

    assert.equal(dust.parameters.bipolar, 0);
});

test("spec_destroySignal frees the Signal's memory", () => {
    const smallAllocator = sig.TLSFAllocator_new(64 * 1024);

    for (let i = 0; i < 1000; i++) {
        const dust = sig.spec_newSignal(smallAllocator, context,
            sig.dsp.Dust_spec(), status);
        assert.equal(status.result, Module.SIG_RESULT_SUCCESS);
        sig.spec_destroySignal(smallAllocator, dust);
    }

    sig.TLSFAllocator_destroy(smallAllocator);
});
