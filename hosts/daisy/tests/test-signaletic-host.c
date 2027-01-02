#include <string.h>
#include <unity.h>
#include <libsignaletic.h>
#include <signaletic-host.h>

#define BLOCK_SIZE 48
#define HEAP_SIZE 1048576
#define NUM_CONTROLS 3

char heapMemory[HEAP_SIZE];
struct sig_AllocatorHeap heap = {.length = HEAP_SIZE, .memory = heapMemory};
struct sig_Allocator allocator = {
    .impl = &sig_TLSFAllocatorImpl,
    .heap = &heap
};
struct sig_AudioSettings audioSettings = {
    .sampleRate = 48000.0f,
    .numChannels = 2,
    .blockSize = BLOCK_SIZE
};
struct sig_SignalContext* context;
struct sig_Status status;

float adcChannels[NUM_CONTROLS];
float dacChannels[NUM_CONTROLS];
float gateInputs[NUM_CONTROLS];
float gpioOutputs[NUM_CONTROLS];
float toggles[NUM_CONTROLS];
float triSwitches[NUM_CONTROLS];
float encoders[NUM_CONTROLS];
float audioInputs[2][BLOCK_SIZE];
float audioOutputs[2][BLOCK_SIZE];
float* audioInputChannels[2] = {audioInputs[0], audioInputs[1]};
float* audioOutputChannels[2] = {audioOutputs[0], audioOutputs[1]};
struct sig_host_HardwareInterface hardware;

void setUp(void) {
    allocator.impl->init(&allocator);
    context = sig_SignalContext_new(&allocator, &audioSettings, NULL);
    sig_Status_init(&status);

    float* controls[7] = {adcChannels, dacChannels, gateInputs, gpioOutputs,
        toggles, triSwitches, encoders};
    for (size_t i = 0; i < 7; i++) {
        sig_fillWithSilence(controls[i], NUM_CONTROLS);
        controls[i][1] = 0.5f;
    }

    for (size_t i = 0; i < 2; i++) {
        sig_fillWithSilence(audioInputs[i], BLOCK_SIZE);
        sig_fillWithSilence(audioOutputs[i], BLOCK_SIZE);
    }

    hardware = (struct sig_host_HardwareInterface) {
        .numAudioInputChannels = 2,
        .audioInputChannels = audioInputChannels,
        .numAudioOutputChannels = 2,
        .audioOutputChannels = audioOutputChannels,
        .numADCChannels = NUM_CONTROLS,
        .adcChannels = adcChannels,
        .numDACChannels = NUM_CONTROLS,
        .dacChannels = dacChannels,
        .numGateInputs = NUM_CONTROLS,
        .gateInputs = gateInputs,
        .numGPIOOutputs = NUM_CONTROLS,
        .gpioOutputs = gpioOutputs,
        .numToggles = NUM_CONTROLS,
        .toggles = toggles,
        .numTriSwitches = NUM_CONTROLS,
        .triSwitches = triSwitches,
        .numEncoders = NUM_CONTROLS,
        .encoders = encoders
    };
}

void tearDown(void) {}

void assertBlockContains(float expected, float_array_ptr actual) {
    for (size_t i = 0; i < BLOCK_SIZE; i++) {
        TEST_ASSERT_FLOAT_WITHIN(1e-4f * fabsf(expected) + 1e-6f, expected,
            FLOAT_ARRAY(actual)[i]);
    }
}

void fillWithRamp(float_array_ptr block) {
    for (size_t i = 0; i < BLOCK_SIZE; i++) {
        FLOAT_ARRAY(block)[i] = (float) i;
    }
}

#define generateAndAssertReadsControl(T) { \
    struct sig_host_##T* signal = sig_host_##T##_new(&allocator, context, \
        NULL); \
    signal->hardware = &hardware; \
    signal->parameters.control = 1; \
    signal->parameters.scale = 4.0f; \
    signal->parameters.offset = 1.0f; \
    signal->signal.generate(signal); \
    assertBlockContains(3.0f, signal->outputs.main); \
    sig_host_##T##_destroy(&allocator, signal); \
}

void test_sig_host_CVIn(void) {
    generateAndAssertReadsControl(CVIn);
}

void test_sig_host_GateIn(void) {
    generateAndAssertReadsControl(GateIn);
}

void test_sig_host_SwitchIn(void) {
    generateAndAssertReadsControl(SwitchIn);
}

void test_sig_host_TriSwitchIn(void) {
    generateAndAssertReadsControl(TriSwitchIn);
}

void test_sig_host_GateIn_readsBlocks(void) {
    float gates[BLOCK_SIZE];
    float* gateInputBlocks[NUM_CONTROLS] = {NULL, gates, NULL};
    fillWithRamp(gates);
    hardware.gateInputBlocks = gateInputBlocks;
    struct sig_host_GateIn* gateIn = sig_host_GateIn_new(&allocator, context,
        NULL);
    gateIn->hardware = &hardware;
    gateIn->parameters.control = 1;
    gateIn->parameters.scale = 2.0f;

    gateIn->signal.generate(gateIn);

    TEST_ASSERT_EQUAL_FLOAT(0.0f, FLOAT_ARRAY(gateIn->outputs.main)[0]);
    TEST_ASSERT_EQUAL_FLOAT(94.0f, FLOAT_ARRAY(gateIn->outputs.main)[47]);
}

void test_sig_host_FilteredCVIn(void) {
    struct sig_host_FilteredCVIn* cvIn = sig_host_FilteredCVIn_new(&allocator,
        context, NULL);
    cvIn->hardware = &hardware;
    cvIn->parameters.control = 1;
    cvIn->parameters.scale = 2.0f;
    cvIn->parameters.time = 0.01f;

    // The output is 60 dB from its target after 480 samples.
    for (size_t i = 0; i < 10; i++) {
        cvIn->signal.generate(cvIn);
    }

    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.999f,
        FLOAT_ARRAY(cvIn->outputs.main)[BLOCK_SIZE - 1]);
}

void test_sig_host_VOctCVIn(void) {
    struct sig_host_VOctCVIn* cvIn = sig_host_VOctCVIn_new(&allocator,
        context, NULL);
    cvIn->hardware = &hardware;
    cvIn->parameters.control = 1;
    cvIn->parameters.scale = 4.0f;
    cvIn->parameters.offset = 1.0f;
    cvIn->parameters.middleFreq = 100.0f;

    cvIn->signal.generate(cvIn);

    // Three octaves above 100 Hz.
    assertBlockContains(800.0f, cvIn->outputs.main);
}

#define generateAndAssertWritesControl(T, values) { \
    float ramp[BLOCK_SIZE]; \
    fillWithRamp(ramp); \
    struct sig_host_##T* signal = sig_host_##T##_new(&allocator, context, \
        NULL); \
    signal->hardware = &hardware; \
    signal->inputs.source = ramp; \
    signal->parameters.control = 2; \
    signal->parameters.scale = 2.0f; \
    signal->parameters.offset = 1.0f; \
    signal->signal.generate(signal); \
    TEST_ASSERT_EQUAL_FLOAT(95.0f, values[2]); \
    TEST_ASSERT_EQUAL_FLOAT(1.0f, FLOAT_ARRAY(signal->outputs.main)[0]); \
    TEST_ASSERT_EQUAL_FLOAT(95.0f, FLOAT_ARRAY(signal->outputs.main)[47]); \
}

void test_sig_host_CVOut(void) {
    generateAndAssertWritesControl(CVOut, dacChannels);
}

void test_sig_host_GateOut(void) {
    generateAndAssertWritesControl(GateOut, gpioOutputs);
}

void test_sig_host_AudioIn(void) {
    struct sig_host_AudioIn* audioIn = sig_host_AudioIn_new(&allocator,
        context, NULL);
    fillWithRamp(audioInputs[1]);
    audioIn->hardware = &hardware;
    audioIn->parameters.channel = 1;
    audioIn->parameters.scale = 0.5f;

    audioIn->signal.generate(audioIn);

    TEST_ASSERT_EQUAL_FLOAT(23.5f, FLOAT_ARRAY(audioIn->outputs.main)[47]);
}

void test_sig_host_AudioOut(void) {
    float ramp[BLOCK_SIZE];
    fillWithRamp(ramp);
    struct sig_host_AudioOut* audioOut = sig_host_AudioOut_new(&allocator,
        context, NULL);
    audioOut->hardware = &hardware;
    audioOut->inputs.source = ramp;
    audioOut->parameters.channel = 1;
    audioOut->parameters.scale = 0.5f;

    audioOut->signal.generate(audioOut);

    TEST_ASSERT_EQUAL_FLOAT(23.5f, audioOutputs[1][47]);
    TEST_ASSERT_EQUAL_FLOAT(0.0f, audioOutputs[0][47]);
}

void test_sig_host_EncoderIn(void) {
    struct sig_host_EncoderIn* encoderIn = sig_host_EncoderIn_new(&allocator,
        context, NULL);
    encoders[1] = 1.0f;
    encoderIn->hardware = &hardware;
    encoderIn->parameters.turnControl = 1;
    encoderIn->parameters.buttonControl = 1;
    encoderIn->parameters.scale = 0.25f;
    encoderIn->parameters.offset = 1.0f;

    encoderIn->signal.generate(encoderIn);
    encoderIn->signal.generate(encoderIn);

    assertBlockContains(1.5f, encoderIn->outputs.main);
    assertBlockContains(1.0f, encoderIn->outputs.increment);
    assertBlockContains(0.5f, encoderIn->outputs.button);
}

void test_sig_host_vocabulary_createsAndDestroysEveryType(void) {
    TEST_ASSERT_EQUAL_size_t(11, sig_host_vocabulary.numEntries);

    for (size_t i = 0; i < sig_host_vocabulary.numEntries; i++) {
        const struct sig_spec_Signal* spec =
            sig_host_vocabulary.entries[i].spec;

        // Any leak uses up the heap.
        for (size_t j = 0; j < 4000; j++) {
            void* signal = sig_Signal_new(&allocator, context, spec, &status);
            TEST_ASSERT_EQUAL_MESSAGE(SIG_RESULT_SUCCESS, status.result,
                spec->name);
            sig_Signal_destroy(&allocator, signal);
        }
    }
}

void test_sig_host_vocabulary_namesAreUnique(void) {
    for (size_t i = 0; i < sig_host_vocabulary.numEntries; i++) {
        for (size_t j = 0; j < i; j++) {
            TEST_ASSERT_TRUE(strcmp(sig_host_vocabulary.entries[i].spec->name,
                sig_host_vocabulary.entries[j].spec->name) != 0);
        }
    }
}

void test_sig_host_CVIn_setsParametersByName(void) {
    struct sig_host_CVIn* cvIn = sig_host_CVIn_new(&allocator, context, NULL);
    cvIn->hardware = &hardware;

    sig_Signal_set(cvIn, "control", 1.0f, &status);
    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
    sig_Signal_set(cvIn, "scale", 6.0f, &status);
    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
    cvIn->signal.generate(cvIn);

    assertBlockContains(3.0f, cvIn->outputs.main);
}

#define generateAndAssertIgnoresMissingControl(T) { \
    struct sig_host_##T* signal = sig_host_##T##_new(&allocator, context, \
        NULL); \
    signal->hardware = &hardware; \
    signal->parameters.control = 1.0f; \
    signal->parameters.offset = 1.0f; \
    signal->signal.generate(signal); \
    assertBlockContains(1.0f, signal->outputs.main); \
    sig_host_##T##_destroy(&allocator, signal); \
}

void test_sig_host_inputsReadZeroFromMissingControls(void) {
    hardware.numADCChannels = 1;
    hardware.numGateInputs = 1;
    hardware.numToggles = 1;
    hardware.numTriSwitches = 1;

    generateAndAssertIgnoresMissingControl(CVIn);
    generateAndAssertIgnoresMissingControl(GateIn);
    generateAndAssertIgnoresMissingControl(SwitchIn);
    generateAndAssertIgnoresMissingControl(TriSwitchIn);
}

void test_sig_host_readControl_missingIndexes(void) {
    TEST_ASSERT_EQUAL_FLOAT(0.5f, sig_host_readControl(adcChannels, 2, 1.0f));
    TEST_ASSERT_EQUAL_FLOAT(0.0f, sig_host_readControl(adcChannels, 1, 1.0f));
    TEST_ASSERT_EQUAL_FLOAT(0.0f,
        sig_host_readControl(&adcChannels[1], 1, -1.0f));
    TEST_ASSERT_EQUAL_FLOAT(0.0f,
        sig_host_readControl(&adcChannels[1], 1, NAN));
    TEST_ASSERT_EQUAL_FLOAT(0.0f, sig_host_readControl(NULL, 0, 0.0f));
}

void test_sig_host_outputsSkipMissingControls(void) {
    hardware.numDACChannels = 1;
    hardware.numGPIOOutputs = 1;
    float_array_ptr source = sig_AudioBlock_newWithValue(&allocator,
        &audioSettings, 2.0f, NULL);
    struct sig_host_CVOut* cvOut = sig_host_CVOut_new(&allocator, context,
        NULL);
    cvOut->hardware = &hardware;
    cvOut->parameters.control = 1.0f;
    cvOut->inputs.source = source;
    struct sig_host_GateOut* gateOut = sig_host_GateOut_new(&allocator,
        context, NULL);
    gateOut->hardware = &hardware;
    gateOut->parameters.control = 1.0f;
    gateOut->inputs.source = source;

    cvOut->signal.generate(cvOut);
    gateOut->signal.generate(gateOut);

    TEST_ASSERT_EQUAL_FLOAT(0.5f, dacChannels[1]);
    TEST_ASSERT_EQUAL_FLOAT(0.5f, gpioOutputs[1]);
    assertBlockContains(2.0f, cvOut->outputs.main);
    assertBlockContains(2.0f, gateOut->outputs.main);
}

void test_sig_host_GateIn_ignoresMissingBlocks(void) {
    float gates[BLOCK_SIZE];
    float* gateInputBlocks[NUM_CONTROLS] = {NULL, gates, NULL};
    fillWithRamp(gates);
    hardware.gateInputBlocks = gateInputBlocks;
    hardware.numGateInputs = 1;
    struct sig_host_GateIn* gateIn = sig_host_GateIn_new(&allocator, context,
        NULL);
    gateIn->hardware = &hardware;
    gateIn->parameters.control = 1.0f;

    gateIn->signal.generate(gateIn);

    assertBlockContains(0.0f, gateIn->outputs.main);
}

void test_sig_host_AudioIn_becomesSilentWhenChannelIsMissing(void) {
    sig_fillWithValue(audioInputs[1], BLOCK_SIZE, 0.25f);
    struct sig_host_AudioIn* audioIn = sig_host_AudioIn_new(&allocator,
        context, NULL);
    audioIn->hardware = &hardware;
    audioIn->parameters.channel = 1.0f;
    audioIn->signal.generate(audioIn);
    assertBlockContains(0.25f, audioIn->outputs.main);

    audioIn->parameters.channel = 2.0f;
    audioIn->signal.generate(audioIn);

    assertBlockContains(0.0f, audioIn->outputs.main);
}

void test_sig_host_AudioOut_passesThroughSource(void) {
    struct sig_host_AudioOut* audioOut = sig_host_AudioOut_new(&allocator,
        context, NULL);
    audioOut->hardware = &hardware;
    audioOut->parameters.scale = 0.5f;
    audioOut->inputs.source = sig_AudioBlock_newWithValue(&allocator,
        &audioSettings, 0.5f, NULL);

    audioOut->signal.generate(audioOut);
    assertBlockContains(0.25f, audioOut->outputs.main);

    // The output does not depend on whether the channel exists.
    audioOut->parameters.channel = 2.0f;
    audioOut->parameters.scale = 1.0f;
    audioOut->signal.generate(audioOut);
    assertBlockContains(0.5f, audioOut->outputs.main);
}

// Without hardware, every type but VOctCVIn generates silence. With no control
// voltage, VOctCVIn generates its middle frequency.
void test_sig_host_vocabulary_generatesWithoutHardware(void) {
    for (size_t i = 0; i < sig_host_vocabulary.numEntries; i++) {
        const struct sig_spec_Signal* spec =
            sig_host_vocabulary.entries[i].spec;
        struct sig_Signal* signal = (struct sig_Signal*) sig_Signal_new(
            &allocator, context, spec, &status);
        float expected = spec == &sig_host_VOctCVIn_spec ? 261.6256f : 0.0f;

        signal->generate(signal);

        for (size_t j = 0; j < spec->numOutputs; j++) {
            assertBlockContains(expected,
                *sig_spec_blockAt(signal, &spec->outputs[j]));
        }
    }
}

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_sig_host_CVIn);
    RUN_TEST(test_sig_host_GateIn);
    RUN_TEST(test_sig_host_GateIn_readsBlocks);
    RUN_TEST(test_sig_host_SwitchIn);
    RUN_TEST(test_sig_host_TriSwitchIn);
    RUN_TEST(test_sig_host_FilteredCVIn);
    RUN_TEST(test_sig_host_VOctCVIn);
    RUN_TEST(test_sig_host_CVOut);
    RUN_TEST(test_sig_host_GateOut);
    RUN_TEST(test_sig_host_AudioIn);
    RUN_TEST(test_sig_host_AudioOut);
    RUN_TEST(test_sig_host_EncoderIn);
    RUN_TEST(test_sig_host_vocabulary_createsAndDestroysEveryType);
    RUN_TEST(test_sig_host_vocabulary_namesAreUnique);
    RUN_TEST(test_sig_host_CVIn_setsParametersByName);
    RUN_TEST(test_sig_host_inputsReadZeroFromMissingControls);
    RUN_TEST(test_sig_host_readControl_missingIndexes);
    RUN_TEST(test_sig_host_outputsSkipMissingControls);
    RUN_TEST(test_sig_host_GateIn_ignoresMissingBlocks);
    RUN_TEST(test_sig_host_AudioIn_becomesSilentWhenChannelIsMissing);
    RUN_TEST(test_sig_host_AudioOut_passesThroughSource);
    RUN_TEST(test_sig_host_vocabulary_generatesWithoutHardware);

    return UNITY_END();
}
