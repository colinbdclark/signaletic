// Tests the bindings for the functions that design oversampling filters.
"use strict";

const assert = require("node:assert/strict");
const path = require("node:path");
const {before, beforeEach, test} = require("node:test");

const HEAP_SIZE = 4 * 1024 * 1024;
const TABLE_CAPACITY = 256;

let Module;
let sig;
let allocator;
let status;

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
});

function assertSuccess() {
    assert.equal(status.result, Module.SIG_RESULT_SUCCESS);
}

test("design_halfband_designStage designs an FIR table", () => {
    const type = Module.SIG_FILTER_HALFBAND_FIR;
    const workspace = sig.design_RemezWorkspace_new(allocator, status);
    const taps = sig.samples_new(allocator, TABLE_CAPACITY);

    const numTaps = sig.design_halfband_designStage(workspace, type, 0, 60,
        taps, TABLE_CAPACITY, status);

    assertSuccess();
    assert.equal(numTaps, 11);
    // 60 dB is a gain of 0.001.
    assert.ok(sig.design_halfband_stopbandDeviation(type, taps, numTaps,
        0) <= 0.001);
    assert.ok(sig.design_halfband_passbandDeviation(type, taps, numTaps,
        0) <= 0.001);
    sig.design_RemezWorkspace_destroy(allocator, workspace);
});

test("an Upsampler accepts a design created in JavaScript", () => {
    const design = sig.filter_OversamplingDesign_new(allocator, status);
    const storage = sig.samples_new(allocator, TABLE_CAPACITY);

    // An IIR design does not need a workspace.
    sig.design_oversamplingDesign(null, Module.SIG_FILTER_HALFBAND_IIR, 80,
        storage, TABLE_CAPACITY, design, status);

    assertSuccess();
    assert.ok(sig.design_roundTripRipple(design, 4) < 0.001);
    const upsampler = sig.filter_Upsampler_new(allocator, design, 16, 64,
        status);
    assertSuccess();
    sig.filter_Upsampler_destroy(allocator, upsampler);
    sig.filter_OversamplingDesign_destroy(allocator, design);
});

test("design_solveLinearSystem solves a system", () => {
    // x + y = 3 and x - y = 1.
    const values = [1, 1, 3, 1, -1, 1];
    // A double occupies the space of two floats.
    const augmented = sig.samples_new(allocator, 2 * values.length);
    const solution = sig.samples_new(allocator, 4);
    // The allocator may not align its memory for a Float64Array.
    const memory = new DataView(Module.HEAPF32.buffer);
    values.forEach((value, i) =>
        memory.setFloat64(augmented + 8 * i, value, true));

    sig.design_solveLinearSystem(augmented, 2, solution, status);

    assertSuccess();
    assert.equal(memory.getFloat64(solution, true), 2);
    assert.equal(memory.getFloat64(solution + 8, true), 1);
});

// The allocator may not align its memory for a Float64Array.
function readDouble(pointer) {
    return new DataView(Module.HEAPF32.buffer).getFloat64(pointer, true);
}

function assertNear(actual, expected) {
    assert.ok(Math.abs(actual - expected) < 1e-6,
        `${actual} is not near ${expected}`);
}

test("the design functions return a stage's edge and response", () => {
    const design = sig.oversampling_fir60();
    const taps = sig.samples_new(allocator, 1);
    Module.HEAPF32[taps / Float32Array.BYTES_PER_ELEMENT] = 0.5;

    assertNear(sig.design_passbandEdge(0), 1.308996939);
    assertNear(sig.design_halfband_response(Module.SIG_FILTER_HALFBAND_FIR,
        taps, 1, Math.PI / 2), 0.5);
    // A half-band FIR filter is 6 dB down halfway, in each direction.
    assertNear(sig.design_roundTripGain(design, 1, Math.PI), -12.041199827);
});

test("design_remezOneBand finds the coefficients of a filter", () => {
    const workspace = sig.design_RemezWorkspace_new(allocator, status);
    const coefficients = sig.samples_new(allocator, 2);

    sig.design_remezOneBand(workspace, 1, 2 * Math.PI / 3, coefficients,
        status);

    assertSuccess();
    assertNear(readDouble(coefficients), 1.333333333);
    sig.design_RemezWorkspace_destroy(allocator, workspace);
});

test("design_ellipticHalfband calculates the coefficients of a filter", () => {
    const coefficients = sig.samples_new(allocator, 12);

    sig.design_ellipticHalfband(6, 8 / 96, coefficients);

    assertNear(readDouble(coefficients), 0.0441819094);
    assertNear(readDouble(coefficients + 40), 0.894889653);
});
