#include <unity.h>
#include <libsignaletic.h>
#include <signaletic-host.h>
#include "../examples/bluemchen/filter/include/bob-filter.h"
#include "../examples/bluemchen/looper/include/looper.h"
#include "../examples/lichen-four/cv-tools/include/dynamic-scale-offset.hpp"
#include "../examples/shared/include/bifocals-ladder.h"
#include "../examples/shared/include/multi-tap-delay.h"
#include "../examples/shared/include/scaled-clock-frequency.h"
#include "../examples/shared/include/summed-cv-in.h"

#define BLOCK_SIZE 48
#define HEAP_SIZE 1048576

char heapMemory[HEAP_SIZE];
struct sig_AllocatorHeap heap = {.length = HEAP_SIZE, .memory = heapMemory};
struct sig_Allocator allocator = {
    .impl = &sig_TLSFAllocatorImpl,
    .heap = &heap
};
struct sig_AudioSettings audioSettings = {
    .sampleRate = 48000.0f,
    .numChannels = 1,
    .blockSize = BLOCK_SIZE
};
struct sig_SignalContext* context;

void setUp(void) {
    allocator.impl->init(&allocator);
    context = sig_SignalContext_new(&allocator, &audioSettings, NULL);
}

void tearDown(void) {}

float_array_ptr newBlock(float value) {
    return sig_AudioBlock_newWithValue(&allocator, &audioSettings, value, NULL);
}

void generateAndAssertLastSample(float expected, size_t numBlocks,
    void* signal, float_array_ptr output) {
    for (size_t i = 0; i < numBlocks; i++) {
        ((struct sig_Signal*) signal)->generate(signal);
    }

    TEST_ASSERT_FLOAT_WITHIN(1e-3f, expected,
        FLOAT_ARRAY(output)[BLOCK_SIZE - 1]);
}

void test_sig_dsp_DynamicScaleOffset(void) {
    struct sig_dsp_DynamicScaleOffset* signal =
        sig_dsp_DynamicScaleOffset_new(&allocator, context, NULL);
    signal->inputs.source = newBlock(0.5f);
    generateAndAssertLastSample(0.5f, 1, signal, signal->outputs.main);

    signal->inputs.scale = newBlock(4.0f);
    signal->inputs.offset = newBlock(1.0f);
    generateAndAssertLastSample(3.0f, 1, signal, signal->outputs.main);
}

void test_sig_dsp_ScaledClockFrequency(void) {
    struct sig_dsp_ScaledClockFrequency* clock =
        sig_dsp_ScaledClockFrequency_new(&allocator, context, NULL);
    clock->inputs.clock = newBlock(0.0f);
    FLOAT_ARRAY(clock->inputs.clock)[0] = 1.0f;

    // The clock pulses once per block, which is 1000 times per second.
    generateAndAssertLastSample(1000.0f, 3, clock, clock->outputs.main);

    clock->inputs.scale = newBlock(0.25f);
    generateAndAssertLastSample(250.0f, 1, clock, clock->outputs.main);
}

void test_sig_dsp_MultiTapDelay(void) {
    float times[2] = {0.0f, 0.001f};
    float gains[2] = {1.0f, 0.5f};
    struct sig_Buffer tapTimes = {.length = 2, .samples = times};
    struct sig_Buffer tapGains = {.length = 2, .samples = gains};
    struct sig_dsp_MultiTapDelay* delay = sig_dsp_MultiTapDelay_new(&allocator,
        context, NULL);
    delay->delayLine = sig_DelayLine_new(&allocator, 256, NULL);
    delay->tapTimes = &tapTimes;
    delay->tapGains = &tapGains;
    delay->inputs.source = newBlock(1.0f);

    // The second tap is one block late.
    generateAndAssertLastSample(1.0f, 1, delay, delay->outputs.main);
    generateAndAssertLastSample(1.5f, 1, delay, delay->outputs.main);

    delay->parameters.scale = 2.0f;
    delay->parameters.offset = 1.0f;
    generateAndAssertLastSample(4.0f, 1, delay, delay->outputs.main);
}

void test_sig_dsp_Bob_passesLowFrequencies(void) {
    struct sig_dsp_Bob* filter = sig_dsp_Bob_new(&allocator, context, NULL);
    filter->inputs.source = newBlock(0.1f);
    filter->inputs.frequency = newBlock(1000.0f);
    generateAndAssertLastSample(0.1f, 100, filter, filter->outputs.main);
    generateAndAssertLastSample(0.1f, 1, filter, filter->outputs.twoPole);
    generateAndAssertLastSample(0.1f, 1, filter, filter->outputs.fourPole);
}

void test_sig_dsp_BifocalsLadder_passesLowFrequencies(void) {
    struct sig_dsp_BifocalsLadder* filter = sig_dsp_BifocalsLadder_new(
        &allocator, context, NULL);
    filter->inputs.source = newBlock(0.01f);
    filter->inputs.frequency = newBlock(1000.0f);
    filter->inputs.wavefolderGain = newBlock(1.0f);
    generateAndAssertLastSample(0.01f, 100, filter, filter->outputs.main);
}

void test_sig_dsp_Looper_repeatsRecording(void) {
    struct sig_Buffer* buffer = sig_Buffer_new(&allocator, 1024, NULL);
    struct sig_dsp_Looper* looper = sig_dsp_Looper_new(&allocator, context,
        NULL);
    sig_dsp_Looper_setBuffer(looper, buffer);
    looper->inputs.source = newBlock(0.5f);
    looper->inputs.record = newBlock(1.0f);

    // The recording is limited with a hyperbolic tangent.
    generateAndAssertLastSample(0.4621f, 2, looper, looper->outputs.main);

    looper->inputs.source = newBlock(0.0f);
    looper->inputs.record = newBlock(0.0f);
    generateAndAssertLastSample(0.4621f, 4, looper, looper->outputs.main);

    looper->inputs.clear = newBlock(1.0f);
    generateAndAssertLastSample(0.0f, 1, looper, looper->outputs.main);
}

void setAndAssertSuccess(void* signal, const char* name, float value) {
    struct sig_Status status;
    sig_Status_init(&status);
    sig_Signal_set(signal, name, value, &status);
    TEST_ASSERT_EQUAL_MESSAGE(SIG_RESULT_SUCCESS, status.result, name);
}

void test_sig_host_SummedCVIn(void) {
    float adcChannels[2] = {0.5f, 0.25f};
    struct sig_host_HardwareInterface hardware = {
        .numADCChannels = 2,
        .adcChannels = adcChannels
    };
    struct sig_host_SummedCVIn* cvIn = sig_host_SummedCVIn_new(&allocator,
        context, NULL);
    generateAndAssertLastSample(0.0f, 1, cvIn, cvIn->outputs.main);

    cvIn->hardware = &hardware;
    setAndAssertSuccess(cvIn, "leftScale", 2.0f);
    setAndAssertSuccess(cvIn, "leftOffset", 1.0f);
    setAndAssertSuccess(cvIn, "rightControl", 1.0f);
    setAndAssertSuccess(cvIn, "rightScale", 4.0f);
    setAndAssertSuccess(cvIn, "rightOffset", 10.0f);
    generateAndAssertLastSample(13.0f, 1, cvIn, cvIn->outputs.main);
}

void test_sig_dsp_ScaledClockFrequency_scalesBPM(void) {
    struct sig_dsp_ScaledClockFrequency* clock =
        sig_dsp_ScaledClockFrequency_new(&allocator, context, NULL);
    clock->inputs.clock = newBlock(0.0f);
    FLOAT_ARRAY(clock->inputs.clock)[0] = 1.0f;
    clock->inputs.scale = newBlock(0.001f);
    generateAndAssertLastSample(60.0f, 3, clock, clock->outputs.bpm);
}

void test_sig_dsp_Looper_outputsSourceWithoutBuffer(void) {
    struct sig_dsp_Looper* looper = sig_dsp_Looper_new(&allocator, context,
        NULL);
    looper->inputs.source = newBlock(0.5f);
    looper->inputs.record = newBlock(1.0f);
    generateAndAssertLastSample(0.5f, 2, looper, looper->outputs.main);

    looper->inputs.record = newBlock(0.0f);
    looper->inputs.clear = newBlock(1.0f);
    generateAndAssertLastSample(0.5f, 2, looper, looper->outputs.main);
}

void test_sig_dsp_BifocalsLadder_new_doesNotFold(void) {
    struct sig_dsp_BifocalsLadder* filter = sig_dsp_BifocalsLadder_new(
        &allocator, context, NULL);
    filter->inputs.source = newBlock(0.01f);
    generateAndAssertLastSample(0.01f, 100, filter, filter->outputs.main);
}

const struct sig_spec_Signal* const exampleSpecs[] = {
    &sig_dsp_BifocalsLadder_spec,
    &sig_dsp_Bob_spec,
    &sig_dsp_DynamicScaleOffset_spec,
    &sig_dsp_Looper_spec,
    &sig_dsp_MultiTapDelay_spec,
    &sig_dsp_ScaledClockFrequency_spec,
    &sig_host_SummedCVIn_spec
};

void test_exampleSpecs_areSilentByDefault(void) {
    struct sig_Status status;
    sig_Status_init(&status);

    for (size_t i = 0; i < sizeof(exampleSpecs) / sizeof(exampleSpecs[0]);
        i++) {
        const struct sig_spec_Signal* spec = exampleSpecs[i];
        void* signal = sig_Signal_new(&allocator, context, spec, &status);
        TEST_ASSERT_EQUAL_MESSAGE(SIG_RESULT_SUCCESS, status.result,
            spec->name);

        ((struct sig_Signal*) signal)->generate(signal);

        for (size_t j = 0; j < spec->numOutputs; j++) {
            float* output = FLOAT_ARRAY(*sig_spec_blockAt(signal,
                &spec->outputs[j]));
            TEST_ASSERT_EACH_EQUAL_FLOAT_MESSAGE(0.0f, output, BLOCK_SIZE,
                spec->name);
        }
        sig_Signal_destroy(&allocator, signal);
    }
}

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_sig_dsp_DynamicScaleOffset);
    RUN_TEST(test_sig_dsp_ScaledClockFrequency);
    RUN_TEST(test_sig_dsp_MultiTapDelay);
    RUN_TEST(test_sig_dsp_Bob_passesLowFrequencies);
    RUN_TEST(test_sig_dsp_BifocalsLadder_passesLowFrequencies);
    RUN_TEST(test_sig_dsp_Looper_repeatsRecording);
    RUN_TEST(test_sig_host_SummedCVIn);
    RUN_TEST(test_sig_dsp_ScaledClockFrequency_scalesBPM);
    RUN_TEST(test_sig_dsp_Looper_outputsSourceWithoutBuffer);
    RUN_TEST(test_sig_dsp_BifocalsLadder_new_doesNotFold);
    RUN_TEST(test_exampleSpecs_areSilentByDefault);

    return UNITY_END();
}
