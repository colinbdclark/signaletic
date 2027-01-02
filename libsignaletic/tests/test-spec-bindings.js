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
    status = sig.Status_new(allocator);
    audioSettings = sig.AudioSettings_new(allocator, status);
    context = sig.SignalContext_new(allocator, audioSettings, status);
});

beforeEach(() => {
    status = sig.Status_new(allocator);
});

function newSignalAndAssertSuccess(spec, struct) {
    const pointer = sig.Signal_new(allocator, context, spec, status);
    assert.equal(status.result, Module.SIG_RESULT_SUCCESS);

    return Module.wrapPointer(pointer, struct);
}

function newBlock(value) {
    return sig.AudioBlock_newWithValue(allocator, audioSettings, value, status);
}

function newBuffer(samples) {
    const buffer = sig.Buffer_new(allocator, samples.length, status);
    Module.HEAPF32.set(samples,
        buffer.samples / Float32Array.BYTES_PER_ELEMENT);

    return buffer;
}

function newPulseBlock(period) {
    const block = newBlock(0);
    const start = block / Float32Array.BYTES_PER_ELEMENT;
    for (let i = 0; i < audioSettings.blockSize; i += period) {
        Module.HEAPF32[start + i] = 1;
    }

    return block;
}

function firstSample(block) {
    return Module.HEAPF32[block / Float32Array.BYTES_PER_ELEMENT];
}

function lastSample(block) {
    return Module.HEAPF32[block / Float32Array.BYTES_PER_ELEMENT +
        audioSettings.blockSize - 1];
}

function generate(signal) {
    const signals = sig.List_new(allocator, 1, status);
    sig.List_append(signals, signal, status);
    sig.evaluateSignals(signals);
}

const signalCases = [
    {
        name: "Abs",
        structName: "sig_dsp_Abs",
        inputs: {source: -6},
        expected: 6
    },
    {
        name: "Clamp",
        structName: "sig_dsp_Clamp",
        inputs: {source: 6},
        expected: 1
    },
    {
        name: "ScaleOffset",
        structName: "sig_dsp_ScaleOffset",
        inputs: {source: 6},
        expected: 6
    },
    {
        name: "Add",
        structName: "sig_dsp_BinaryOp",
        inputs: {left: 6, right: 3},
        expected: 9
    },
    {
        name: "Sub",
        structName: "sig_dsp_BinaryOp",
        inputs: {left: 6, right: 3},
        expected: 3
    },
    {
        name: "Invert",
        structName: "sig_dsp_Invert",
        inputs: {source: 6},
        expected: -6
    },
    {
        name: "Detent",
        structName: "sig_dsp_Detent",
        inputs: {source: 6.5},
        expected: 6.5
    },
    {
        name: "LinearMap",
        structName: "sig_dsp_LinearMap",
        inputs: {source: 1},
        expected: 1
    },
    {
        name: "LinearToFreq",
        structName: "sig_dsp_LinearToFreq",
        inputs: {source: 1},
        expected: 2 * Math.fround(261.6256)
    },
    {
        name: "Tanh",
        structName: "sig_dsp_Tanh",
        inputs: {source: 20},
        expected: 1
    },
    {
        name: "Branch",
        structName: "sig_dsp_Branch",
        inputs: {off: 2, on: 3, condition: 1},
        expected: 3
    },
    {
        name: "Sine",
        structName: "sig_dsp_Sine",
        inputs: {source: Math.PI / 2},
        expected: 1
    },
    {
        name: "LinearXFade",
        structName: "sig_dsp_LinearXFade",
        inputs: {left: 2, right: 4, mix: 0.5},
        expected: 3.5
    },
    {
        name: "SineWavefolder",
        structName: "sig_dsp_SineWavefolder",
        inputs: {source: 0.5, gain: 2, factor: Math.PI},
        expected: 2.5
    },
    {
        name: "EMA",
        structName: "sig_dsp_EMA",
        inputs: {source: 10},
        expected: 1
    },
    {
        name: "Smooth",
        structName: "sig_dsp_Smooth",
        inputs: {source: 0},
        expected: 0
    },
    {
        name: "ToggleGate",
        structName: "sig_dsp_ToggleGate",
        inputs: {trigger: 1},
        expected: 1
    },
    {
        name: "GatedTimer",
        structName: "sig_dsp_GatedTimer",
        inputs: {gate: 1},
        expected: 1
    },
    {
        name: "TimedTriggerCounter",
        structName: "sig_dsp_TimedTriggerCounter",
        inputs: {source: 1},
        expected: 1
    },
    {
        name: "Accumulate",
        structName: "sig_dsp_Accumulate",
        inputs: {source: 0.5},
        expected: 0.5
    },
    {
        name: "DCBlock",
        structName: "sig_dsp_DCBlock",
        inputs: {source: 6},
        expected: 6
    },
    {
        name: "NoiseGate",
        structName: "sig_dsp_NoiseGate",
        inputs: {source: 6, threshold: 3},
        expected: 6
    },
    {
        name: "SoftClip",
        structName: "sig_dsp_SoftClip",
        inputs: {source: 0.5},
        expected: 0.5
    },
    {
        name: "ClockSource",
        structName: "sig_dsp_ClockSource",
        inputs: {pulse: 0.5},
        expected: 1
    },
    {
        name: "Calibrator",
        structName: "sig_dsp_Calibrator",
        inputs: {source: 2.5},
        expected: 2.5
    },
    {
        name: "Delay",
        structName: "sig_dsp_Delay",
        inputs: {source: 6},
        expected: 6
    },
    {
        name: "DelayTap",
        structName: "sig_dsp_Delay",
        inputs: {source: 6},
        expected: 6
    },
    {
        name: "Allpass",
        structName: "sig_dsp_Allpass",
        inputs: {source: 6},
        expected: 6
    },
    {
        name: "Value",
        structName: "sig_dsp_Value",
        inputs: {},
        expected: 1
    },
    {
        name: "RatioPhasor",
        structName: "sig_dsp_RatioPhasor",
        inputs: {reference: 0.25, numerator: 2},
        expected: 0.5
    },
    {
        name: "SineOscillator",
        structName: "sig_dsp_Oscillator",
        inputs: {phaseOffset: 0.25, mul: 2, add: 3},
        expected: 5
    },
    {
        name: "LFTriangle",
        structName: "sig_dsp_Oscillator",
        inputs: {phaseOffset: 0.5, mul: 2, add: 3},
        expected: 1
    },
    {
        name: "FastLFSineOscillator",
        structName: "sig_dsp_FastLFSineOscillator",
        inputs: {frequency: 0, add: 6},
        expected: 6
    },
    {
        name: "TiltEQ",
        structName: "sig_dsp_TiltEQ",
        inputs: {source: 6},
        expected: 6
    }
];

for (const {name, structName, inputs, expected} of signalCases) {
    test(`${name} is created from its specification`, () => {
        const spec = sig.dsp[`${name}_spec`]();
        const signal = newSignalAndAssertSuccess(spec, Module[structName]);
        for (const [inputName, value] of Object.entries(inputs)) {
            signal.inputs[inputName] = newBlock(value);
        }

        generate(signal);

        assert.equal(firstSample(signal.outputs.main), expected);
    });
}

test("ClockDetector is created from its specification", () => {
    const detector = newSignalAndAssertSuccess(sig.dsp.ClockDetector_spec(),
        Module.sig_dsp_ClockDetector);
    detector.inputs.source = newPulseBlock(24);

    generate(detector);

    assert.equal(lastSample(detector.outputs.main), 2000);
    assert.equal(lastSample(detector.outputs.bpm), 120000);
});

test("ClockPhasor is created from its specification", () => {
    const phasor = newSignalAndAssertSuccess(sig.dsp.ClockPhasor_spec(),
        Module.sig_dsp_ClockPhasor);
    phasor.inputs.pulse = newPulseBlock(8);

    generate(phasor);

    // The block ends seven eighths of the way through a cycle.
    assert.equal(lastSample(phasor.outputs.main), 0.875);
});

test("Phasor is created from its specification", () => {
    const phasor = newSignalAndAssertSuccess(sig.dsp.Phasor_spec(),
        Module.sig_dsp_Phasor);
    phasor.inputs.frequency = newBlock(audioSettings.sampleRate / 64);

    generate(phasor);

    // Each sample is a 64th of a cycle.
    assert.equal(lastSample(phasor.outputs.main), 47 / 64);
});

test("an oscillator's eoc output is 1.0 at the start of a cycle", () => {
    const sine = newSignalAndAssertSuccess(sig.dsp.SineOscillator_spec(),
        Module.sig_dsp_Oscillator);
    sine.inputs.frequency = newBlock(audioSettings.sampleRate / 32);

    generate(sine);

    const start = sine.outputs.eoc / Float32Array.BYTES_PER_ELEMENT;
    assert.equal(Module.HEAPF32[start + 31], 0);
    assert.equal(Module.HEAPF32[start + 32], 1);
    assert.equal(Module.HEAPF32[start + 33], 0);
});

const filterCases = [
    {name: "OnePoleLowPass", structName: "sig_dsp_OnePole", output: "main"},
    {name: "SVF", structName: "sig_dsp_SVF", output: "low"},
    {name: "SVFLowPass", structName: "sig_dsp_SVFLowPass", output: "main"},
    {name: "Ladder", structName: "sig_dsp_Ladder", output: "main"}
];

for (const {name, structName, output} of filterCases) {
    test(`${name} is created from its specification`, () => {
        const filter = newSignalAndAssertSuccess(sig.dsp[`${name}_spec`](),
            Module[structName]);
        filter.inputs.source = newBlock(0.01);
        filter.inputs.frequency = newBlock(audioSettings.sampleRate / 4);

        generate(filter);

        const difference = lastSample(filter.outputs[output]) - 0.01;
        assert.ok(Math.abs(difference) < 0.0001, `off by ${difference}`);
    });
}

test("OnePoleHighPass is created from its specification", () => {
    const filter = newSignalAndAssertSuccess(sig.dsp.OnePoleHighPass_spec(),
        Module.sig_dsp_OnePole);
    filter.inputs.source = newBlock(1);
    filter.inputs.frequency = newBlock(audioSettings.sampleRate / 4);

    generate(filter);

    // The filter passes the start of a constant source, and then blocks it.
    assert.ok(firstSample(filter.outputs.main) > 0.5);
    assert.ok(Math.abs(lastSample(filter.outputs.main)) < 0.0001);
});

test("DelayWrite is created from its specification", () => {
    const delayWrite = newSignalAndAssertSuccess(sig.dsp.DelayWrite_spec(),
        Module.sig_dsp_DelayWrite);
    delayWrite.delayLine = sig.DelayLine_new(allocator, 4, status);
    delayWrite.inputs.source = newBlock(6);

    generate(delayWrite);

    assert.equal(sig.DelayLine_readAt(delayWrite.delayLine, 1), 6);
});

test("Comb is created from its specification", () => {
    const comb = newSignalAndAssertSuccess(sig.dsp.Comb_spec(),
        Module.sig_dsp_Comb);
    comb.parameters.maxDelayTime = 2 / audioSettings.sampleRate;
    sig.Signal_prepare(comb, context, status);
    assert.equal(status.result, Module.SIG_RESULT_SUCCESS);
    comb.inputs.source = newBlock(6);
    comb.inputs.delayTime = newBlock(2 / audioSettings.sampleRate);

    generate(comb);

    assert.equal(firstSample(comb.outputs.main), 0);
    assert.equal(lastSample(comb.outputs.main), 6);
});

const wavetableCases = [
    {name: "WavetableOscillator", member: "wavetable"},
    {name: "WavetableReader", member: "wavetable"},
    {name: "WavetableBankOscillator", member: "wavetables"},
    {name: "WavetableBankReader", member: "wavetables"},
    {name: "AdditiveWavetableBankOscillator", member: "wavetables"},
    {name: "AdditiveWavetableBankReader", member: "wavetables"}
];

function newWavetables(name) {
    if (name.startsWith("Additive")) {
        return sig.AdditiveWavetableBank_new(allocator,
            sig.STANDARD_WAVEFORMS(0), 1, 6, 256, 20, 20000,
            Module.sig_HarmonicTaper_NONE, status);
    }

    const wavetable = newBuffer(Array.from({length: 256},
        (_, i) => Math.sin(2 * Math.PI * i / 256)));
    if (!name.includes("Bank")) {
        return wavetable;
    }

    // The bank contains an array of pointers to its wavetables.
    const waves = sig.samples_new(allocator, 1, status);
    new Uint32Array(Module.HEAPF32.buffer, waves, 1)[0] =
        Module.getPointer(wavetable);
    const bank = sig.WavetableBank_new(allocator, 1, 1, status);
    sig.WavetableBank_init(bank, waves, 1);

    return bank;
}

for (const {name, member} of wavetableCases) {
    test(`${name} is created from its specification`, () => {
        const signal = newSignalAndAssertSuccess(sig.dsp[`${name}_spec`](),
            Module[`sig_dsp_${name}`]);
        signal.inputs.phaseOffset = newBlock(0.25);
        signal.inputs.mul = newBlock(2);
        signal.inputs.add = newBlock(3);

        generate(signal);
        assert.equal(firstSample(signal.outputs.main), 0);

        signal[member] = newWavetables(name);
        generate(signal);
        const difference = firstSample(signal.outputs.main) - 5;
        assert.ok(Math.abs(difference) < 0.0001, `off by ${difference}`);
    });
}

test("List is created from its specification", () => {
    const list = newSignalAndAssertSuccess(sig.dsp.List_spec(),
        Module.sig_dsp_List);
    list.list = newBuffer([10, 20, 30]);
    list.inputs.index = newBlock(0.5);

    generate(list);

    assert.equal(firstSample(list.outputs.main), 20);
    assert.equal(firstSample(list.outputs.index), 1);
    assert.equal(firstSample(list.outputs.length), 3);
});

test("Sequencer is created from its specification", () => {
    const sequencer = newSignalAndAssertSuccess(sig.dsp.Sequencer_spec(),
        Module.sig_dsp_Sequencer);
    sequencer.durations = newBuffer([24 / audioSettings.sampleRate, 1]);
    sequencer.values = newBuffer([10, 20]);

    generate(sequencer);

    assert.equal(firstSample(sequencer.outputs.main), 10);
    assert.equal(lastSample(sequencer.outputs.main), 20);
    assert.equal(lastSample(sequencer.outputs.index), 1);
});

test("Chorus is created from its specification", () => {
    const chorus = newSignalAndAssertSuccess(sig.dsp.Chorus_spec(),
        Module.sig_dsp_Chorus);
    chorus.inputs.source = newBlock(0.15);

    generate(chorus);

    // The source and its undelayed copy are mixed, and then soft clipped.
    const difference = lastSample(chorus.outputs.main) - 0.0997;
    assert.ok(Math.abs(difference) < 0.0002, `off by ${difference}`);
});

test("Signals created from specifications are connected by name", () => {
    const mul = newSignalAndAssertSuccess(sig.dsp.Mul_spec(),
        Module.sig_dsp_BinaryOp);
    const div = newSignalAndAssertSuccess(sig.dsp.Div_spec(),
        Module.sig_dsp_BinaryOp);
    mul.inputs.left = newBlock(6);
    mul.inputs.right = newBlock(3);
    div.inputs.right = newBlock(2);

    sig.Signal_connect(mul, "main", div, "left", status);

    assert.equal(status.result, Module.SIG_RESULT_SUCCESS);
    sig.dsp.Mul_generate(mul);
    sig.dsp.Div_generate(div);
    assert.equal(firstSample(div.outputs.main), 9);
});

test("a parameter is set by name", () => {
    const gate = newSignalAndAssertSuccess(sig.dsp.TimedGate_spec(),
        Module.sig_dsp_TimedGate);

    sig.Signal_set(gate, "resetOnTrigger", 1, status);

    assert.equal(status.result, Module.SIG_RESULT_SUCCESS);
    assert.equal(gate.parameters.resetOnTrigger, 1);
    assert.equal(gate.parameters.bipolar, 0);
});

test("a name that is not in the specification is reported", () => {
    const dust = newSignalAndAssertSuccess(sig.dsp.Dust_spec(),
        Module.sig_dsp_Dust);
    const gate = newSignalAndAssertSuccess(sig.dsp.TimedGate_spec(),
        Module.sig_dsp_TimedGate);

    sig.Signal_set(dust, "missing", 1, status);
    assert.equal(status.result, Module.SIG_ERROR_NAME_NOT_FOUND);

    status = sig.Status_new(allocator);
    sig.Signal_connect(dust, "main", gate, "missing", status);
    assert.equal(status.result, Module.SIG_ERROR_NAME_NOT_FOUND);
});

test("Signal_reset keeps a Signal's parameters", () => {
    const dust = newSignalAndAssertSuccess(sig.dsp.Dust_spec(),
        Module.sig_dsp_Dust);
    dust.parameters.bipolar = 1;

    sig.Signal_reset(dust, context);

    assert.equal(dust.parameters.bipolar, 1);
});

test("Signal_init restores a used Signal to its defaults", () => {
    const dust = newSignalAndAssertSuccess(sig.dsp.Dust_spec(),
        Module.sig_dsp_Dust);
    dust.parameters.bipolar = 1;

    sig.Signal_init(dust, context, sig.dsp.Dust_spec(), status);

    assert.equal(status.result, Module.SIG_RESULT_SUCCESS);
    assert.equal(dust.parameters.bipolar, 0);
});

test("prepareSignals uses the context's allocator", () => {
    const comb = newSignalAndAssertSuccess(sig.dsp.Comb_spec(),
        Module.sig_dsp_Comb);
    const signals = sig.List_new(allocator, 1, status);
    sig.List_append(signals, comb, status);
    context.allocator = sig.TLSFAllocator_new(0);

    sig.prepareSignals(signals, context, status);
    context.allocator = allocator;

    assert.equal(status.result, Module.SIG_ERROR_OUT_OF_MEMORY);
});

test("Signal_setDefaults restores a Signal's defaults", () => {
    const dust = newSignalAndAssertSuccess(sig.dsp.Dust_spec(),
        Module.sig_dsp_Dust);
    dust.parameters.bipolar = 1;

    sig.Signal_setDefaults(dust, context, status);

    assert.equal(status.result, Module.SIG_RESULT_SUCCESS);
    assert.equal(dust.parameters.bipolar, 0);
});

test("Signal_silenceOutputs silences a Signal", () => {
    const value = newSignalAndAssertSuccess(sig.dsp.Value_spec(),
        Module.sig_dsp_Value);
    value.parameters.value = 2;
    sig.dsp.Value_generate(value);

    sig.Signal_silenceOutputs(value);

    const start = value.outputs.main / Float32Array.BYTES_PER_ELEMENT;
    assert.equal(Module.HEAPF32[start], 0);
});

test("ports are found by name", () => {
    const spec = sig.dsp.Dust_spec();
    const dust = newSignalAndAssertSuccess(spec, Module.sig_dsp_Dust);
    dust.parameters.bipolar = 1;

    const bipolar = sig.spec_valueAt(dust, sig.spec_findInput(spec,
        "bipolar"));
    const main = sig.spec_blockAt(dust, sig.spec_findOutput(spec, "main"));

    assert.equal(Module.HEAPF32[bipolar / Float32Array.BYTES_PER_ELEMENT], 1);
    const pointers = new Uint32Array(Module.HEAPF32.buffer);
    assert.equal(pointers[main / Uint32Array.BYTES_PER_ELEMENT],
        dust.outputs.main);
    assert.equal(Module.getPointer(sig.spec_findInput(spec, "missing")), 0);
});

test("the context provides default frequencies", () => {
    assert.equal(firstSample(context.oscillatorFrequency.outputs.main), 440);
    assert.equal(firstSample(context.filterFrequency.outputs.main), 1000);
});

test("Signal_destroy frees the Signal's memory", () => {
    const smallAllocator = sig.TLSFAllocator_new(64 * 1024);

    for (let i = 0; i < 1000; i++) {
        const dust = sig.Signal_new(smallAllocator, context,
            sig.dsp.Dust_spec(), status);
        assert.equal(status.result, Module.SIG_RESULT_SUCCESS);
        sig.Signal_destroy(smallAllocator, dust);
    }

    sig.TLSFAllocator_destroy(smallAllocator);
});

// ConstantValue and the oversampled Signals have constructors with additional
// arguments.
function simpleConstructorNames() {
    const names = Object.getOwnPropertyNames(Module.Signals.prototype)
        .filter((name) => name.endsWith("_new") && sig.dsp[name].length === 3);
    assert.notEqual(names.length, 0);

    return names;
}

test("constructors create Signals with their own specifications", () => {
    for (const name of simpleConstructorNames()) {
        const signal = sig.dsp[name](allocator, context, status);

        assert.equal(status.result, Module.SIG_RESULT_SUCCESS, name);
        // The specification is the third pointer in a Signal.
        const spec = new Uint32Array(Module.HEAPF32.buffer,
            Module.getPointer(signal), 3)[2];
        const expected = sig.dsp[name.replace("_new", "_spec")]();
        assert.equal(spec, Module.getPointer(expected), name);
        sig.Signal_destroy(allocator, signal);
    }
});

test("constructors report failed allocations", () => {
    const fullAllocator = sig.TLSFAllocator_new(0);

    for (const name of simpleConstructorNames()) {
        status = sig.Status_new(allocator);

        const signal = sig.dsp[name](fullAllocator, context, status);

        assert.equal(Module.getPointer(signal), 0, name);
        assert.equal(status.result, Module.SIG_ERROR_OUT_OF_MEMORY, name);
    }
});

function vocabularySpecs() {
    const words = new Uint32Array(Module.HEAPF32.buffer);
    const wordAt = (address) => words[address / Uint32Array.BYTES_PER_ELEMENT];
    const vocabulary = Module.getPointer(sig.dsp.vocabulary());
    const entries = wordAt(vocabulary);
    const numEntries = wordAt(vocabulary + 4);

    // An entry contains a pointer to a name and a pointer to a specification.
    return Array.from({length: numEntries}, (_, i) =>
        wordAt(entries + i * 8 + 4));
}

test("the vocabulary contains every specification", () => {
    const names = Object.getOwnPropertyNames(Module.Signals.prototype)
        .filter((name) => name.endsWith("_spec"));
    const specs = vocabularySpecs();

    const missing = names.filter((name) =>
        !specs.includes(Module.getPointer(sig.dsp[name]())));

    assert.deepEqual(missing, []);
    assert.equal(specs.length, names.length);
});
