#include <math.h>
#include <unity.h>
#include <tlsf.h>
#include <libsignaletic.h>
#include "reverb-schroeder-1961.h"
#include "reverb-schroeder-1962.h"
#include "reverb-dodge-jerse.h"
#include "reverb-chowning-1972.h"
#include "reverb-jcrev.h"
#include "reverb-moorer-1979.h"
#include "reverb-selector.h"
#include "reverb-controls.h"

#define SAMPLERATE 96000
#define BLOCK_SIZE 96
#define HEAP_SIZE 64 * 1024 * 1024
#define MAX_RESPONSE_LENGTH SAMPLERATE * 10

uint8_t heapMemory[HEAP_SIZE];

struct sig_AllocatorHeap heap = {
    .length = HEAP_SIZE,
    .memory = (void*) heapMemory
};

struct sig_Allocator allocator = {
    .impl = &sig_TLSFAllocatorImpl,
    .heap = &heap
};

struct sig_AudioSettings audioSettings = {
    .sampleRate = SAMPLERATE,
    .numChannels = 2,
    .blockSize = BLOCK_SIZE
};

struct sig_SignalContext* context;
struct sig_Status status;

void setUp(void) {
    allocator.impl->init(&allocator);
    context = sig_SignalContext_new(&allocator, &audioSettings, NULL);
    sig_Status_init(&status);
}

void tearDown(void) {}

struct ImpulseResponse {
    float left[MAX_RESPONSE_LENGTH];
    float right[MAX_RESPONSE_LENGTH];
};

struct ImpulseResponse response;

void renderImpulseResponse(struct sig_dsp_Reverb* reverb, float duration) {
    float_array_ptr impulse = sig_AudioBlock_new(&allocator, &audioSettings,
        NULL);
    size_t numBlocks = (size_t) (duration * SAMPLERATE) / BLOCK_SIZE;
    reverb->inputs.source = impulse;

    for (size_t i = 0; i < numBlocks; i++) {
        sig_fillWithSilence(impulse, BLOCK_SIZE);
        FLOAT_ARRAY(impulse)[0] = i == 0 ? 1.0f : 0.0f;
        reverb->signal.generate(reverb);

        for (size_t j = 0; j < BLOCK_SIZE; j++) {
            size_t idx = i * BLOCK_SIZE + j;
            response.left[idx] = FLOAT_ARRAY(reverb->outputs.left)[j];
            response.right[idx] = FLOAT_ARRAY(reverb->outputs.right)[j];
        }
    }
}

// Interpolation spreads an echo over neighbouring samples.
float echoAt(float* output, float time) {
    size_t center = (size_t) roundf(time * SAMPLERATE);
    size_t start = center < 2 ? 0 : center - 2;
    float sum = 0.0f;
    for (size_t i = start; i <= center + 2; i++) {
        sum += output[i];
    }

    return sum;
}

void setAndAssertSuccess(void* signal, const char* name, float value) {
    sig_Signal_set(signal, name, value, &status);
    TEST_ASSERT_EQUAL_MESSAGE(SIG_RESULT_SUCCESS, status.result, name);
}

void connectValueAndAssertSuccess(float value, void* signal,
    const char* name) {
    struct sig_dsp_ScaleOffset* source = sig_dsp_ScaleOffset_new(&allocator,
        context, NULL);
    source->parameters.offset = value;
    source->signal.generate(source);
    sig_Signal_connect(source, "main", signal, name, &status);
    TEST_ASSERT_EQUAL_MESSAGE(SIG_RESULT_SUCCESS, status.result, name);
}

float energyAfter(float* output, float startTime) {
    double energy = 0.0;
    for (size_t i = startTime * SAMPLERATE; i < MAX_RESPONSE_LENGTH; i++) {
        energy += (double) output[i] * output[i];
    }

    return (float) energy;
}

// Extrapolates the decay time from -5 to -35 dB, as in ISO 3382.
// The mean of a long window filters out high frequencies.
float decayTimeOf(float* output, float startTime, size_t windowLength) {
    static double energies[MAX_RESPONSE_LENGTH];
    size_t numWindows = MAX_RESPONSE_LENGTH / windowLength;
    size_t firstWindow = (size_t) (startTime * SAMPLERATE) / windowLength;
    double total = 0.0;
    for (size_t i = firstWindow; i < numWindows; i++) {
        double mean = 0.0;
        for (size_t j = 0; j < windowLength; j++) {
            mean += output[i * windowLength + j] / windowLength;
        }
        energies[i] = mean * mean;
        total += energies[i];
    }

    double remaining = total;
    size_t start = 0;
    size_t end = 0;
    for (size_t i = firstWindow; i < numWindows; i++) {
        remaining -= energies[i];
        start = remaining > total * 0.31622777 ? i : start;
        end = remaining > total * 0.00031622777 ? i : end;
    }

    return (float) (end - start) * 2.0f * windowLength / SAMPLERATE;
}

float lowFrequencyDecayTimeOf(float* output) {
    return decayTimeOf(output, 0.0f, BLOCK_SIZE);
}

float pitchNear(float* output, float frequency) {
    double strongest = 0.0;
    float pitch = 0.0f;
    for (int cents = -30; cents <= 30; cents++) {
        float candidate = frequency * powf(2.0f, cents / 1200.0f);
        double phaseIncrement = 6.283185307179586 * candidate / SAMPLERATE;
        double real = 0.0;
        double imaginary = 0.0;
        for (size_t i = 0; i < SAMPLERATE; i++) {
            real += output[i] * cos(phaseIncrement * i);
            imaginary += output[i] * sin(phaseIncrement * i);
        }

        double power = real * real + imaginary * imaginary;
        pitch = power > strongest ? candidate : pitch;
        strongest = power > strongest ? power : strongest;
    }

    return pitch;
}

float_array_ptr newBlock(float value) {
    return sig_AudioBlock_newWithValue(&allocator, &audioSettings, value, NULL);
}

struct sig_dsp_Reverb* newUnscaledReverbAndAssertSuccess(
    sig_dsp_Reverb_newFn newReverb) {
    struct sig_dsp_Reverb* reverb = newReverb(&allocator, context,
        &status);
    sig_Signal_prepare(reverb, context, &status);
    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
    reverb->parameters.level = 1.0f;

    return reverb;
}

float renderPitchIntervalOverThreeOctaves(sig_dsp_Reverb_newFn newReverb,
    float lowPitch) {
    float pitches[2];
    for (int i = 0; i < 2; i++) {
        float octaves = i * 3.0f;
        struct sig_dsp_Reverb* reverb = newUnscaledReverbAndAssertSuccess(
            newReverb);
        reverb->inputs.size = newBlock(0.1f * powf(2.0f, -octaves));
        reverb->inputs.decay = newBlock(10.0f);
        renderImpulseResponse(reverb, 1.0f);
        pitches[i] = pitchNear(response.left,
            lowPitch * powf(2.0f, octaves));
    }

    return 1200.0f * log2f(pitches[1] / pitches[0]);
}

float renderLowFrequencyLevel(sig_dsp_Reverb_newFn newReverb, float size,
    float decay) {
    struct sig_dsp_Reverb* reverb = newReverb(&allocator, context,
        &status);
    sig_Signal_prepare(reverb, context, &status);
    reverb->inputs.size = newBlock(size);
    reverb->inputs.decay = newBlock(decay);
    reverb->inputs.source = newBlock(0.0f);

    size_t numWarmUpBlocks = 5000;
    size_t numBlocks = 25000;
    uint32_t noise = 1;
    double energy = 0.0;
    for (size_t i = 0; i < numBlocks; i++) {
        noise = noise * 1664525 + 1013904223;
        // Uniform noise between the square root of 3 and its inverse
        // has an RMS level of 1.
        float value = ((float) noise / 2147483648.0f - 1.0f) * 1.7320508f;
        sig_fillWithValue(reverb->inputs.source, BLOCK_SIZE, value);
        reverb->signal.generate(reverb);
        for (size_t j = 0; j < BLOCK_SIZE && i >= numWarmUpBlocks; j++) {
            float left = FLOAT_ARRAY(reverb->outputs.left)[j];
            energy += (double) left * left;
        }
    }

    return 10.0f * log10f(energy /
        ((numBlocks - numWarmUpBlocks) * BLOCK_SIZE));
}

void assertEqualLoudness(sig_dsp_Reverb_newFn newReverb, float size,
    float decay) {
    float original = renderLowFrequencyLevel(newReverb, 1.0f, 1.0f);
    float level = renderLowFrequencyLevel(newReverb, size, decay);

    TEST_ASSERT_FLOAT_WITHIN(3.0f, original, level);
}

struct sig_dsp_ReverbSelector* newConstantSelector(void) {
    static struct sig_dsp_Reverb* reverbs[3];
    float values[] = {1.0f, 3.0f, 7.0f};
    for (size_t i = 0; i < 3; i++) {
        reverbs[i] = sig_dsp_Reverb_new(&allocator, context, NULL);
        reverbs[i]->left = newBlock(values[i]);
        reverbs[i]->right = newBlock(-values[i]);
    }

    struct sig_dsp_ReverbSelector* selector = sig_dsp_ReverbSelector_new(
        &allocator, context, reverbs, 3, NULL);
    selector->parameters.fadeTime = 2.0f * BLOCK_SIZE / SAMPLERATE;

    return selector;
}

void selectAndGenerate(struct sig_dsp_ReverbSelector* selector,
    float selection, size_t numBlocks) {
    selector->inputs.selection = newBlock(selection);
    for (size_t i = 0; i < numBlocks; i++) {
        selector->signal.generate(selector);
    }
}

void initBuilder(struct sig_ReverbBuilder* builder) {
    sig_ReverbBuilder_init(builder, &allocator, context, &status);
}

void test_sig_ReverbBuilder_add_bindsByName(void) {
    struct sig_ReverbBuilder builder;
    initBuilder(&builder);
    const struct sig_ReverbBinding bindings[] = {
        {"source", newBlock(3.0f)},
        {"scale", NULL, 2.0f}
    };

    float_array_ptr output = sig_ReverbBuilder_add(&builder,
        &sig_dsp_ScaleOffset_spec, bindings, sig_NUM_BINDINGS(bindings));
    builder.reverb->signal.generate(builder.reverb);

    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
    TEST_ASSERT_EACH_EQUAL_FLOAT(6.0f, output, BLOCK_SIZE);
}

void test_sig_ReverbBuilder_add_bindsInputsToValues(void) {
    struct sig_ReverbBuilder builder;
    initBuilder(&builder);
    const struct sig_ReverbBinding bindings[] = {
        {"left", NULL, 3.0f},
        {"right", NULL, 4.0f}
    };

    float_array_ptr output = sig_ReverbBuilder_add(&builder,
        &sig_dsp_Add_spec, bindings, sig_NUM_BINDINGS(bindings));
    builder.reverb->signal.generate(builder.reverb);

    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);
    TEST_ASSERT_EACH_EQUAL_FLOAT(7.0f, output, BLOCK_SIZE);
}

void addAndAssertResult(const struct sig_spec_Signal* spec,
    struct sig_ReverbBinding binding, enum sig_Result expected) {
    struct sig_ReverbBuilder builder;
    initBuilder(&builder);

    sig_ReverbBuilder_add(&builder, spec, &binding, 1);
    TEST_ASSERT_EQUAL(expected, status.result);

    // A later success doesn't replace an error.
    sig_ReverbBuilder_add(&builder, spec, NULL, 0);
    TEST_ASSERT_EQUAL(expected, status.result);
}

void test_sig_ReverbBuilder_add_reportsUnknownNames(void) {
    struct sig_ReverbBinding binding = {"missing", NULL, 1.0f};
    addAndAssertResult(&sig_dsp_ScaleOffset_spec, binding,
        SIG_ERROR_NAME_NOT_FOUND);
}

void test_sig_ReverbBuilder_add_reportsParametersBoundToOutputs(void) {
    struct sig_ReverbBinding binding = {"scale", newBlock(1.0f)};
    addAndAssertResult(&sig_dsp_ScaleOffset_spec, binding,
        SIG_ERROR_INVALID_ARGUMENT);
}

void test_sig_ReverbBuilder_add_reportsTooManySignals(void) {
    struct sig_ReverbBuilder builder;
    initBuilder(&builder);
    for (size_t i = 0; i < 48; i++) {
        sig_ReverbBuilder_add(&builder, &sig_dsp_Add_spec, NULL, 0);
    }
    TEST_ASSERT_EQUAL(SIG_RESULT_SUCCESS, status.result);

    sig_ReverbBuilder_add(&builder, &sig_dsp_Add_spec, NULL, 0);
    sig_ReverbBuilder_addDelayLine(&builder, 0.1f);

    TEST_ASSERT_EQUAL(SIG_ERROR_EXCEEDS_CAPACITY, status.result);
}

void test_sig_dsp_Schroeder1961Reverb_original(void) {
    struct sig_dsp_Reverb* reverb = newUnscaledReverbAndAssertSuccess(
        sig_dsp_Schroeder1961Reverb_new);

    renderImpulseResponse(reverb, 0.2f);

    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.16807f, echoAt(response.left, 0.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, -0.122451f, echoAt(response.left, 0.1f));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.122451f, echoAt(response.left, 0.068f));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, -0.122451f, echoAt(response.left, 0.06f));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, -0.122451f, echoAt(response.left, 0.0197f));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, -0.122451f,
        echoAt(response.left, 0.00585f));
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(response.left, response.right, 19200);
}

void test_sig_dsp_Schroeder1961Reverb_size(void) {
    struct sig_dsp_Reverb* reverb = newUnscaledReverbAndAssertSuccess(
        sig_dsp_Schroeder1961Reverb_new);
    reverb->inputs.size = newBlock(2.0f);

    renderImpulseResponse(reverb, 0.3f);

    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.16807f, echoAt(response.left, 0.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.0f, echoAt(response.left, 0.00585f));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, -0.122451f, echoAt(response.left, 0.0117f));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, -0.122451f, echoAt(response.left, 0.2f));
}

void test_sig_dsp_Schroeder1961Reverb_decay(void) {
    struct sig_dsp_Reverb* reverb = newUnscaledReverbAndAssertSuccess(
        sig_dsp_Schroeder1961Reverb_new);
    reverb->inputs.decay = newBlock(2.0f);

    renderImpulseResponse(reverb, 0.01f);

    // Doubling the decay time gives gains of 0.7^0.5.
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.409963f, echoAt(response.left, 0.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.83666f,
        FLOAT_ARRAY(reverb->outputs.decayValue)[0]);
}

void test_sig_dsp_Schroeder1962Reverb_original(void) {
    struct sig_dsp_Reverb* reverb = newUnscaledReverbAndAssertSuccess(
        sig_dsp_Schroeder1962Reverb_new);
    reverb->inputs.sourceLevel = newBlock(1.0f);

    renderImpulseResponse(reverb, 0.2f);

    // The output is inverted, so the direct sound is g.
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.893f, echoAt(response.left, 0.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, -0.034043f, echoAt(response.left, 0.03f));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.024803f,
        echoAt(response.left, 0.03585f));
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(response.left, response.right, 19200);
}

void test_sig_dsp_Schroeder1962Reverb_loopOnly(void) {
    struct sig_dsp_Reverb* reverb = newUnscaledReverbAndAssertSuccess(
        sig_dsp_Schroeder1962Reverb_new);

    renderImpulseResponse(reverb, 0.1f);

    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.0f, echoAt(response.left, 0.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, -0.075641f, echoAt(response.left, 0.03f));
}

void test_sig_dsp_Schroeder1962Reverb_equallyLoudAtAnyDecay(void) {
    struct sig_dsp_Reverb* reverb = newUnscaledReverbAndAssertSuccess(
        sig_dsp_Schroeder1962Reverb_new);
    reverb->inputs.decay = newBlock(0.5f);
    renderImpulseResponse(reverb, 10.0f);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f, energyAfter(response.left, 0.0f));

    reverb = newUnscaledReverbAndAssertSuccess(sig_dsp_Schroeder1962Reverb_new);
    reverb->inputs.decay = newBlock(0.1f);
    renderImpulseResponse(reverb, 10.0f);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f, energyAfter(response.left, 0.0f));
}

void test_sig_dsp_Schroeder1962Reverb_size(void) {
    struct sig_dsp_Reverb* reverb = newUnscaledReverbAndAssertSuccess(
        sig_dsp_Schroeder1962Reverb_new);
    reverb->inputs.size = newBlock(2.0f);

    renderImpulseResponse(reverb, 0.1f);

    // The size changes the outer delay, but not the allpass filters.
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.0f, echoAt(response.left, 0.03f));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, -0.075641f, echoAt(response.left, 0.06f));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.05511f, echoAt(response.left, 0.06585f));
}

void test_sig_dsp_Schroeder1962Reverb_minimumSize(void) {
    struct sig_dsp_Reverb* reverb = newUnscaledReverbAndAssertSuccess(
        sig_dsp_Schroeder1962Reverb_new);
    reverb->inputs.size = newBlock(0.001f);

    renderImpulseResponse(reverb, 0.1f);

    // The outer delay can't be shorter than a block.
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.0f, echoAt(response.left, 0.001f));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, -0.075641f, echoAt(response.left, 0.0011f));
}

void test_sig_dsp_DodgeJerseReverb_original(void) {
    struct sig_dsp_Reverb* reverb = newUnscaledReverbAndAssertSuccess(
        sig_dsp_DodgeJerseReverb_new);

    renderImpulseResponse(reverb, 10.0f);

    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.0f, echoAt(response.left, 0.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.098f, echoAt(response.left, 0.0297f));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, -0.0714f, echoAt(response.left, 0.0314f));
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 2.0f,
        lowFrequencyDecayTimeOf(response.left));
}

void test_sig_dsp_DodgeJerseReverb_invertsRightChannel(void) {
    struct sig_dsp_Reverb* reverb = newUnscaledReverbAndAssertSuccess(
        sig_dsp_DodgeJerseReverb_new);

    renderImpulseResponse(reverb, 0.1f);

    TEST_ASSERT_FLOAT_WITHIN(1e-4f, -0.098f, echoAt(response.right, 0.0297f));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.0714f, echoAt(response.right, 0.0314f));
}

void test_sig_dsp_DodgeJerseReverb_sizeKeepsDecayTime(void) {
    struct sig_dsp_Reverb* reverb = newUnscaledReverbAndAssertSuccess(
        sig_dsp_DodgeJerseReverb_new);
    reverb->inputs.size = newBlock(2.0f);

    renderImpulseResponse(reverb, 10.0f);

    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.0f, echoAt(response.left, 0.0297f));
    // The input is louder because the combs repeat half as often.
    TEST_ASSERT_FLOAT_WITHIN(1e-3f, 0.13041f, echoAt(response.left, 0.0594f));
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 2.0f,
        lowFrequencyDecayTimeOf(response.left));
}

void test_sig_dsp_DodgeJerseReverb_decay(void) {
    struct sig_dsp_Reverb* reverb = newUnscaledReverbAndAssertSuccess(
        sig_dsp_DodgeJerseReverb_new);
    reverb->inputs.decay = newBlock(0.5f);

    renderImpulseResponse(reverb, 10.0f);

    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 1.0f,
        FLOAT_ARRAY(reverb->outputs.decayValue)[0]);
    TEST_ASSERT_FLOAT_WITHIN(0.05f, 1.0f,
        lowFrequencyDecayTimeOf(response.left));
}

void test_sig_dsp_DodgeJerseReverb_tracksOctaves(void) {
    float interval = renderPitchIntervalOverThreeOctaves(
        sig_dsp_DodgeJerseReverb_new, 336.7f);

    TEST_ASSERT_FLOAT_WITHIN(5.0f, 3600.0f, interval);
}

void test_sig_dsp_Chowning1972Reverb_original(void) {
    struct sig_dsp_Reverb* reverb = newUnscaledReverbAndAssertSuccess(
        sig_dsp_Chowning1972Reverb_new);

    renderImpulseResponse(reverb, 10.0f);

    TEST_ASSERT_FLOAT_WITHIN(1e-4f, -0.0686f, echoAt(response.left, 0.06404f));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, -0.0686f, echoAt(response.left, 0.07468f));
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 2.0f,
        lowFrequencyDecayTimeOf(response.left));
}

void test_sig_dsp_Chowning1972Reverb_hasDifferentStereoMixes(void) {
    struct sig_dsp_Reverb* reverb = newUnscaledReverbAndAssertSuccess(
        sig_dsp_Chowning1972Reverb_new);

    renderImpulseResponse(reverb, 0.1f);

    // The first comb is inverted in the right channel, but the second isn't.
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.0686f, echoAt(response.right, 0.06404f));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, -0.0686f,
        echoAt(response.right, 0.07468f));
}

void test_sig_dsp_Chowning1972Reverb_sizeAndDecay(void) {
    struct sig_dsp_Reverb* reverb = newUnscaledReverbAndAssertSuccess(
        sig_dsp_Chowning1972Reverb_new);
    reverb->inputs.size = newBlock(0.5f);
    reverb->inputs.decay = newBlock(0.5f);

    renderImpulseResponse(reverb, 10.0f);

    TEST_ASSERT_FLOAT_WITHIN(1e-4f, -0.0686f, echoAt(response.left, 0.03202f));
    TEST_ASSERT_FLOAT_WITHIN(0.05f, 1.0f,
        lowFrequencyDecayTimeOf(response.left));
}

void test_sig_dsp_Chowning1972Reverb_tracksOctaves(void) {
    float interval = renderPitchIntervalOverThreeOctaves(
        sig_dsp_Chowning1972Reverb_new, 156.2f);

    TEST_ASSERT_FLOAT_WITHIN(5.0f, 3600.0f, interval);
}

void test_sig_dsp_JCRev_original(void) {
    struct sig_dsp_Reverb* reverb = newUnscaledReverbAndAssertSuccess(
        sig_dsp_JCRev_new);

    renderImpulseResponse(reverb, 10.0f);

    // Each channel has a different delay after the combs.
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.0686f, echoAt(response.left, 0.15482f));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.0f, echoAt(response.right, 0.15482f));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.0686f, echoAt(response.right, 0.16582f));
    TEST_ASSERT_FLOAT_WITHIN(0.12f, 2.52f,
        lowFrequencyDecayTimeOf(response.left));
}

void test_sig_dsp_JCRev_sizeAndDecay(void) {
    struct sig_dsp_Reverb* reverb = newUnscaledReverbAndAssertSuccess(
        sig_dsp_JCRev_new);
    reverb->inputs.size = newBlock(0.5f);
    reverb->inputs.decay = newBlock(0.5f);

    renderImpulseResponse(reverb, 10.0f);

    // The size doesn't change the delays after the combs.
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.0686f, echoAt(response.left, 0.10041f));
    TEST_ASSERT_FLOAT_WITHIN(0.06f, 1.26f,
        lowFrequencyDecayTimeOf(response.left));
}

void test_sig_dsp_JCRev_tracksOctaves(void) {
    float interval = renderPitchIntervalOverThreeOctaves(
        sig_dsp_JCRev_new, 91.9f);

    TEST_ASSERT_FLOAT_WITHIN(5.0f, 3600.0f, interval);
}

void test_sig_dsp_Moorer1979Reverb_original(void) {
    struct sig_dsp_Reverb* reverb = newUnscaledReverbAndAssertSuccess(
        sig_dsp_Moorer1979Reverb_new);

    renderImpulseResponse(reverb, 10.0f);

    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.125f, echoAt(response.left, 0.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.105125f,
        echoAt(response.left, 0.0043f));
    // The last early echo and the first late echo arrive together.
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.002225f,
        echoAt(response.left, 0.0797f));
    // Moorer's decay times are for the reverb that follows the early echoes,
    // and have an error of about 10%.
    TEST_ASSERT_FLOAT_WITHIN(0.22f, 2.15f,
        decayTimeOf(response.left, 0.08f, 1));
    TEST_ASSERT_EQUAL_FLOAT_ARRAY(response.left, response.right, 96000);
}

void test_sig_dsp_Moorer1979Reverb_size(void) {
    struct sig_dsp_Reverb* reverb = newUnscaledReverbAndAssertSuccess(
        sig_dsp_Moorer1979Reverb_new);
    renderImpulseResponse(reverb, 10.0f);
    float originalDecayTime = lowFrequencyDecayTimeOf(response.left);

    reverb = newUnscaledReverbAndAssertSuccess(sig_dsp_Moorer1979Reverb_new);
    reverb->inputs.size = newBlock(2.0f);
    renderImpulseResponse(reverb, 10.0f);

    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.105125f,
        echoAt(response.left, 0.0086f));
    // The first late echo is louder because the combs repeat half as often.
    TEST_ASSERT_FLOAT_WITHIN(1e-3f, -0.00213f,
        echoAt(response.left, 0.1594f));
    TEST_ASSERT_FLOAT_WITHIN(0.15f, originalDecayTime,
        lowFrequencyDecayTimeOf(response.left));
}

void test_sig_dsp_Moorer1979Reverb_decay(void) {
    struct sig_dsp_Reverb* reverb = newUnscaledReverbAndAssertSuccess(
        sig_dsp_Moorer1979Reverb_new);
    reverb->inputs.decay = newBlock(2.0f);

    renderImpulseResponse(reverb, 10.0f);

    TEST_ASSERT_FLOAT_WITHIN(0.43f, 4.3f,
        decayTimeOf(response.left, 0.08f, 1));
}

void test_sig_dsp_Moorer1979Reverb_tracksOctaves(void) {
    float interval = renderPitchIntervalOverThreeOctaves(
        sig_dsp_Moorer1979Reverb_new, 199.9f);

    TEST_ASSERT_FLOAT_WITHIN(5.0f, 3600.0f, interval);
}

void test_sig_dsp_Reverb_level(void) {
    struct sig_dsp_Reverb* reverb = newUnscaledReverbAndAssertSuccess(
        sig_dsp_Chowning1972Reverb_new);
    reverb->parameters.level = 2.0f;

    renderImpulseResponse(reverb, 0.1f);

    TEST_ASSERT_FLOAT_WITHIN(1e-4f, -0.1372f, echoAt(response.left, 0.06404f));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.1372f, echoAt(response.right, 0.06404f));
}

void test_sig_dsp_Reverb_reset_silencesReverb(void) {
    sig_dsp_Reverb_newFn newReverbs[] = {
        sig_dsp_Schroeder1961Reverb_new, sig_dsp_Schroeder1962Reverb_new,
        sig_dsp_DodgeJerseReverb_new, sig_dsp_Chowning1972Reverb_new,
        sig_dsp_JCRev_new, sig_dsp_Moorer1979Reverb_new
    };

    for (size_t i = 0; i < 6; i++) {
        setUp();
        struct sig_dsp_Reverb* reverb = newUnscaledReverbAndAssertSuccess(
            newReverbs[i]);
        renderImpulseResponse(reverb, 0.3f);
        reverb->inputs.source = newBlock(0.0f);

        sig_dsp_Reverb_reset(reverb, context);

        // Every delay is shorter than this.
        for (size_t j = 0; j < SAMPLERATE / BLOCK_SIZE; j++) {
            reverb->signal.generate(reverb);
            TEST_ASSERT_EACH_EQUAL_FLOAT(0.0f, reverb->outputs.left,
                BLOCK_SIZE);
            TEST_ASSERT_EACH_EQUAL_FLOAT(0.0f, reverb->outputs.right,
                BLOCK_SIZE);
        }
    }
}

void test_sig_dsp_Reverb_reset_restartsReverb(void) {
    struct sig_dsp_Reverb* reverb = newUnscaledReverbAndAssertSuccess(
        sig_dsp_JCRev_new);
    renderImpulseResponse(reverb, 0.3f);
    static struct ImpulseResponse first;
    first = response;

    sig_Signal_reset(reverb, context);
    renderImpulseResponse(reverb, 0.3f);

    TEST_ASSERT_EQUAL_FLOAT_ARRAY(first.left, response.left, SAMPLERATE / 4);
}

void test_sig_dsp_ReverbSelector_outputsFirstReverb(void) {
    struct sig_dsp_ReverbSelector* selector = newConstantSelector();

    selectAndGenerate(selector, 0.0f, 1);

    TEST_ASSERT_EACH_EQUAL_FLOAT(1.0f, selector->outputs.left, BLOCK_SIZE);
    TEST_ASSERT_EACH_EQUAL_FLOAT(-1.0f, selector->outputs.right, BLOCK_SIZE);
}

void test_sig_dsp_ReverbSelector_crossfades(void) {
    struct sig_dsp_ReverbSelector* selector = newConstantSelector();
    selectAndGenerate(selector, 0.0f, 1);

    selectAndGenerate(selector, 1.0f, 1);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 1.5f,
        FLOAT_ARRAY(selector->outputs.left)[47]);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 2.0f,
        FLOAT_ARRAY(selector->outputs.left)[95]);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, -2.0f,
        FLOAT_ARRAY(selector->outputs.right)[95]);

    selectAndGenerate(selector, 1.0f, 2);
    TEST_ASSERT_EACH_EQUAL_FLOAT(3.0f, selector->outputs.left, BLOCK_SIZE);
}

void test_sig_dsp_ReverbSelector_finishesFadeBeforeNext(void) {
    struct sig_dsp_ReverbSelector* selector = newConstantSelector();
    selectAndGenerate(selector, 0.0f, 1);
    selectAndGenerate(selector, 1.0f, 1);

    selectAndGenerate(selector, 2.0f, 1);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 3.0f,
        FLOAT_ARRAY(selector->outputs.left)[95]);

    selectAndGenerate(selector, 2.0f, 1);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 5.0f,
        FLOAT_ARRAY(selector->outputs.left)[95]);
}

void test_sig_dsp_ReverbSelector_ignoresInvalidSelections(void) {
    struct sig_dsp_ReverbSelector* selector = newConstantSelector();

    selectAndGenerate(selector, 9.0f, 3);
    TEST_ASSERT_EACH_EQUAL_FLOAT(7.0f, selector->outputs.left, BLOCK_SIZE);

    sig_dsp_ReverbSelector_clearStale(selector, context);
    selectAndGenerate(selector, -1.0f, 3);
    TEST_ASSERT_EACH_EQUAL_FLOAT(1.0f, selector->outputs.left, BLOCK_SIZE);
}

void test_sig_dsp_ReverbSelector_waitsForReverbToClear(void) {
    struct sig_dsp_ReverbSelector* selector = newConstantSelector();
    selectAndGenerate(selector, 0.0f, 1);
    selectAndGenerate(selector, 1.0f, 3);

    selectAndGenerate(selector, 0.0f, 3);
    TEST_ASSERT_EACH_EQUAL_FLOAT(3.0f, selector->outputs.left, BLOCK_SIZE);

    sig_dsp_ReverbSelector_clearStale(selector, context);
    selectAndGenerate(selector, 0.0f, 3);
    TEST_ASSERT_EACH_EQUAL_FLOAT(1.0f, selector->outputs.left, BLOCK_SIZE);
}

void test_sig_dsp_ReverbSelector_clearsPreviousSound(void) {
    struct sig_dsp_Reverb* reverbs[] = {
        sig_dsp_DodgeJerseReverb_new(&allocator, context, &status),
        sig_dsp_Chowning1972Reverb_new(&allocator, context, &status)
    };
    struct sig_dsp_ReverbSelector* selector = sig_dsp_ReverbSelector_new(
        &allocator, context, reverbs, 2, NULL);
    sig_Signal_prepare(selector, context, &status);
    selector->inputs.source = newBlock(1.0f);
    selectAndGenerate(selector, 0.0f, 1000);
    selector->inputs.source = newBlock(0.0f);
    selectAndGenerate(selector, 1.0f, 1000);

    sig_dsp_ReverbSelector_clearStale(selector, context);
    selectAndGenerate(selector, 0.0f, 1000);

    TEST_ASSERT_EACH_EQUAL_FLOAT(0.0f, selector->outputs.left, BLOCK_SIZE);
}

size_t numEvaluations = 0;

void countEvaluation(void* signal) {
    (void) signal;
    numEvaluations++;
}

void test_sig_dsp_ReverbSelector_evaluatesOnlySelectedReverb(void) {
    struct sig_dsp_ReverbSelector* selector = newConstantSelector();
    selector->reverbs[1]->signal.generate = countEvaluation;
    numEvaluations = 0;

    selectAndGenerate(selector, 0.0f, 10);
    TEST_ASSERT_EQUAL(0, numEvaluations);

    selectAndGenerate(selector, 1.0f, 10);
    TEST_ASSERT_EQUAL(10, numEvaluations);

    // The fade back to the first reverb takes two blocks.
    sig_dsp_ReverbSelector_clearStale(selector, context);
    selectAndGenerate(selector, 0.0f, 10);
    TEST_ASSERT_EQUAL(12, numEvaluations);
}

struct sig_dsp_ReverbControls* newControls(void) {
    struct sig_dsp_ReverbControls* controls = sig_dsp_ReverbControls_new(
        &allocator, context, NULL);
    controls->parameters.numReverbs = 3;
    controls->parameters.mixStep = 0.25f;

    return controls;
}

void turnEncoder(struct sig_dsp_ReverbControls* controls, float increment,
    float button) {
    controls->inputs.increment = newBlock(increment);
    controls->inputs.button = newBlock(button);
    controls->signal.generate(controls);
}

void setButton(struct sig_dsp_ReverbControls* controls, float button) {
    turnEncoder(controls, 0.0f, button);
}

void assertControls(struct sig_dsp_ReverbControls* controls, float selection,
    float mix, float original) {
    TEST_ASSERT_EACH_EQUAL_FLOAT(selection, controls->outputs.selection,
        BLOCK_SIZE);
    TEST_ASSERT_EACH_EQUAL_FLOAT(mix, controls->outputs.mix, BLOCK_SIZE);
    TEST_ASSERT_EACH_EQUAL_FLOAT(original, controls->outputs.original,
        BLOCK_SIZE);
}

void test_sig_dsp_ReverbControls_initialValues(void) {
    struct sig_dsp_ReverbControls* controls = newControls();

    setButton(controls, 0.0f);

    assertControls(controls, 0.0f, 0.5f, 0.0f);
}

void test_sig_dsp_ReverbControls_turningSelects(void) {
    struct sig_dsp_ReverbControls* controls = newControls();

    turnEncoder(controls, 1.0f, 0.0f);
    assertControls(controls, 1.0f, 0.5f, 0.0f);
    setButton(controls, 0.0f);
    assertControls(controls, 1.0f, 0.5f, 0.0f);
    turnEncoder(controls, 1.0f, 0.0f);
    assertControls(controls, 2.0f, 0.5f, 0.0f);

    turnEncoder(controls, 1.0f, 0.0f);
    assertControls(controls, 0.0f, 0.5f, 0.0f);
    turnEncoder(controls, -1.0f, 0.0f);
    assertControls(controls, 2.0f, 0.5f, 0.0f);
}

void test_sig_dsp_ReverbControls_pressingTogglesOriginal(void) {
    struct sig_dsp_ReverbControls* controls = newControls();

    setButton(controls, 1.0f);
    assertControls(controls, 0.0f, 0.5f, 0.0f);
    setButton(controls, 0.0f);
    assertControls(controls, 0.0f, 0.5f, 1.0f);
    setButton(controls, 0.0f);
    assertControls(controls, 0.0f, 0.5f, 1.0f);

    setButton(controls, 1.0f);
    setButton(controls, 0.0f);
    assertControls(controls, 0.0f, 0.5f, 0.0f);
}

void test_sig_dsp_ReverbControls_pressingAndTurningMixes(void) {
    struct sig_dsp_ReverbControls* controls = newControls();

    setButton(controls, 1.0f);
    turnEncoder(controls, 1.0f, 1.0f);
    assertControls(controls, 0.0f, 0.75f, 0.0f);
    turnEncoder(controls, 1.0f, 1.0f);
    turnEncoder(controls, 1.0f, 1.0f);
    assertControls(controls, 0.0f, 1.0f, 0.0f);
    turnEncoder(controls, -1.0f, 1.0f);
    assertControls(controls, 0.0f, 0.75f, 0.0f);

    // Releasing the button after a turn doesn't toggle the original settings,
    // but the next press does.
    setButton(controls, 0.0f);
    assertControls(controls, 0.0f, 0.75f, 0.0f);
    setButton(controls, 1.0f);
    setButton(controls, 0.0f);
    assertControls(controls, 0.0f, 0.75f, 1.0f);
}

void test_sig_dsp_DodgeJerseReverb_equallyLoud(void) {
    assertEqualLoudness(sig_dsp_DodgeJerseReverb_new, 0.1f, 1.0f);
    assertEqualLoudness(sig_dsp_DodgeJerseReverb_new, 1.0f, 5.0f);
}

void test_sig_dsp_Chowning1972Reverb_equallyLoud(void) {
    assertEqualLoudness(sig_dsp_Chowning1972Reverb_new, 0.1f, 1.0f);
    assertEqualLoudness(sig_dsp_Chowning1972Reverb_new, 1.0f, 5.0f);
}

void test_sig_dsp_JCRev_equallyLoud(void) {
    assertEqualLoudness(sig_dsp_JCRev_new, 0.1f, 1.0f);
    assertEqualLoudness(sig_dsp_JCRev_new, 1.0f, 5.0f);
}

void test_sig_dsp_Moorer1979Reverb_equallyLoudAtAnyDecay(void) {
    assertEqualLoudness(sig_dsp_Moorer1979Reverb_new, 1.0f, 0.2f);
    assertEqualLoudness(sig_dsp_Moorer1979Reverb_new, 1.0f, 5.0f);
}

void test_sig_dsp_Reverb_levelsMatch(void) {
    sig_dsp_Reverb_newFn newReverbs[] = {
        sig_dsp_Schroeder1961Reverb_new, sig_dsp_Schroeder1962Reverb_new,
        sig_dsp_DodgeJerseReverb_new, sig_dsp_Chowning1972Reverb_new,
        sig_dsp_JCRev_new, sig_dsp_Moorer1979Reverb_new
    };

    for (size_t i = 0; i < 6; i++) {
        setUp();
        TEST_ASSERT_FLOAT_WITHIN(1.5f, -6.0f,
            renderLowFrequencyLevel(newReverbs[i], 1.0f, 1.0f));
    }
}

void test_sig_dsp_ReverbControls_glidesToOriginal(void) {
    struct sig_dsp_ReverbControls* controls = newControls();
    controls->parameters.glideTime = 2.0f * BLOCK_SIZE / SAMPLERATE;
    setButton(controls, 1.0f);
    TEST_ASSERT_EACH_EQUAL_FLOAT(0.0f, controls->outputs.smoothedOriginal,
        BLOCK_SIZE);

    setButton(controls, 0.0f);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.25f,
        FLOAT_ARRAY(controls->outputs.smoothedOriginal)[47]);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.5f,
        FLOAT_ARRAY(controls->outputs.smoothedOriginal)[95]);

    // The glide ends at exactly 1 so that the original settings are exact.
    setButton(controls, 0.0f);
    setButton(controls, 0.0f);
    for (size_t i = 0; i < BLOCK_SIZE; i++) {
        TEST_ASSERT_TRUE(
            FLOAT_ARRAY(controls->outputs.smoothedOriginal)[i] == 1.0f);
    }

    // It glides back from wherever it is.
    setButton(controls, 1.0f);
    setButton(controls, 0.0f);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.5f,
        FLOAT_ARRAY(controls->outputs.smoothedOriginal)[95]);
}

void test_sig_dsp_ReverbSelector_startsReverbWithoutClick(void) {
    struct sig_dsp_Reverb* reverbs[] = {
        sig_dsp_Reverb_new(&allocator, context, NULL),
        sig_dsp_Chowning1972Reverb_new(&allocator, context, &status)
    };
    reverbs[0]->left = newBlock(0.0f);
    struct sig_dsp_ReverbSelector* selector = sig_dsp_ReverbSelector_new(
        &allocator, context, reverbs, 2, NULL);
    sig_Signal_prepare(selector, context, &status);
    selector->inputs.source = newBlock(1.0f);

    float previous = 0.0f;
    float largestStep = 0.0f;
    for (size_t i = 0; i < 500; i++) {
        selectAndGenerate(selector, 1.0f, 1);
        for (size_t j = 0; j < BLOCK_SIZE; j++) {
            float sample = FLOAT_ARRAY(selector->outputs.left)[j];
            largestStep = fmaxf(largestStep, fabsf(sample - previous));
            previous = sample;
        }
    }

    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, largestStep);
}

void test_sig_dsp_FeedbackGain_spec(void) {
    struct sig_dsp_FeedbackGain* gain = sig_dsp_FeedbackGain_new(&allocator,
        context, NULL);
    connectValueAndAssertSuccess(0.2f, gain, "delayTime");
    connectValueAndAssertSuccess(0.3f, gain, "decayTime");
    setAndAssertSuccess(gain, "maxDelayTime", 0.1f);

    // A third of the decay time is a decay of 20 dB.
    gain->signal.generate(gain);
    TEST_ASSERT_EACH_EQUAL_FLOAT(0.1f, gain->outputs.main, BLOCK_SIZE);

    setAndAssertSuccess(gain, "maxGain", 0.05f);
    gain->signal.generate(gain);
    TEST_ASSERT_EACH_EQUAL_FLOAT(0.05f, gain->outputs.main, BLOCK_SIZE);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.feedbackGain",
        sig_dsp_FeedbackGain_spec.name);
}

void test_sig_dsp_EqualLoudness_spec(void) {
    struct sig_dsp_EqualLoudness* loudness = sig_dsp_EqualLoudness_new(
        &allocator, context, NULL);
    connectValueAndAssertSuccess(3.0f, loudness, "source");
    connectValueAndAssertSuccess(0.6f, loudness, "gain");
    setAndAssertSuccess(loudness, "originalGain", 0.8f);

    loudness->signal.generate(loudness);

    TEST_ASSERT_EACH_EQUAL_FLOAT(4.0f, loudness->outputs.main, BLOCK_SIZE);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.equalLoudness",
        sig_dsp_EqualLoudness_spec.name);
}

void test_sig_dsp_Schroeder1962ReverbMixer_spec(void) {
    struct sig_dsp_Schroeder1962ReverbMixer* mixer =
        sig_dsp_Schroeder1962ReverbMixer_new(&allocator, context, NULL);
    connectValueAndAssertSuccess(1.0f, mixer, "source");
    connectValueAndAssertSuccess(2.0f, mixer, "loop");
    connectValueAndAssertSuccess(0.6f, mixer, "g");

    mixer->signal.generate(mixer);
    TEST_ASSERT_EACH_EQUAL_FLOAT(-1.6f, mixer->outputs.main, BLOCK_SIZE);

    connectValueAndAssertSuccess(1.0f, mixer, "sourceLevel");
    mixer->signal.generate(mixer);
    TEST_ASSERT_EACH_EQUAL_FLOAT(-0.68f, mixer->outputs.main, BLOCK_SIZE);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.schroeder1962ReverbMixer",
        sig_dsp_Schroeder1962ReverbMixer_spec.name);
}

void test_sig_dsp_Reverb_spec(void) {
    struct sig_dsp_Reverb* reverb = sig_dsp_Reverb_new(&allocator, context,
        NULL);
    connectValueAndAssertSuccess(2.0f, reverb, "source");
    connectValueAndAssertSuccess(3.0f, reverb, "size");
    connectValueAndAssertSuccess(4.0f, reverb, "decay");
    connectValueAndAssertSuccess(5.0f, reverb, "sourceLevel");
    setAndAssertSuccess(reverb, "level", 0.5f);

    reverb->signal.generate(reverb);

    // Without any other Signals, a reverb outputs its source.
    TEST_ASSERT_EACH_EQUAL_FLOAT(1.0f, reverb->outputs.left, BLOCK_SIZE);
    TEST_ASSERT_EACH_EQUAL_FLOAT(1.0f, reverb->outputs.right, BLOCK_SIZE);
    TEST_ASSERT_EACH_EQUAL_FLOAT(4.0f, reverb->outputs.decayValue, BLOCK_SIZE);
    TEST_ASSERT_EACH_EQUAL_FLOAT(2.0f, reverb->outputs.source, BLOCK_SIZE);
    TEST_ASSERT_EACH_EQUAL_FLOAT(3.0f, reverb->outputs.size, BLOCK_SIZE);
    TEST_ASSERT_EACH_EQUAL_FLOAT(4.0f, reverb->outputs.decay, BLOCK_SIZE);
    TEST_ASSERT_EACH_EQUAL_FLOAT(5.0f, reverb->outputs.sourceLevel,
        BLOCK_SIZE);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.reverb", sig_dsp_Reverb_spec.name);
}

void test_sig_dsp_ReverbSelector_spec(void) {
    struct sig_dsp_ReverbSelector* selector = newConstantSelector();
    connectValueAndAssertSuccess(1.0f, selector, "selection");
    setAndAssertSuccess(selector, "fadeTime", 1.0f * BLOCK_SIZE / SAMPLERATE);

    selector->signal.generate(selector);

    TEST_ASSERT_EQUAL_FLOAT(3.0f,
        FLOAT_ARRAY(selector->outputs.left)[BLOCK_SIZE - 1]);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.reverbSelector",
        sig_dsp_ReverbSelector_spec.name);
}

void test_sig_dsp_ReverbSelector_isSilentWithoutReverbs(void) {
    struct sig_dsp_ReverbSelector* selector = sig_dsp_ReverbSelector_new(
        &allocator, context, NULL, 0, NULL);
    connectValueAndAssertSuccess(1.0f, selector, "source");

    selector->signal.generate(selector);
    sig_dsp_ReverbSelector_clearStale(selector, context);

    TEST_ASSERT_EACH_EQUAL_FLOAT(0.0f, selector->outputs.left, BLOCK_SIZE);
    TEST_ASSERT_EACH_EQUAL_FLOAT(0.0f, selector->outputs.right, BLOCK_SIZE);
}

void test_sig_dsp_ReverbControls_spec(void) {
    struct sig_dsp_ReverbControls* controls = sig_dsp_ReverbControls_new(
        &allocator, context, NULL);
    setAndAssertSuccess(controls, "numReverbs", 3.0f);
    setAndAssertSuccess(controls, "mixStep", 0.25f);
    connectValueAndAssertSuccess(2.0f, controls, "increment");

    controls->signal.generate(controls);
    assertControls(controls, 2.0f, 0.5f, 0.0f);

    connectValueAndAssertSuccess(1.0f, controls, "button");
    controls->signal.generate(controls);
    assertControls(controls, 2.0f, 1.0f, 0.0f);
    TEST_ASSERT_EQUAL_STRING("sig.dsp.reverbControls",
        sig_dsp_ReverbControls_spec.name);
}

void test_sig_ReverbBuilder_addDelayLine_reportsFailedAllocation(void) {
    struct sig_AllocatorHeap fullHeap = {.length = 0, .memory = NULL};
    struct sig_Allocator fullAllocator = {
        .impl = &sig_TLSFAllocatorImpl,
        .heap = &fullHeap
    };
    struct sig_ReverbBuilder builder;
    sig_ReverbBuilder_init(&builder, &allocator, context, &status);
    context->allocator = &fullAllocator;

    TEST_ASSERT_NULL(sig_ReverbBuilder_addDelayLine(&builder, 0.1f));
    TEST_ASSERT_EQUAL(SIG_ERROR_OUT_OF_MEMORY, status.result);
}

void test_sig_ReverbBuilder_addSignal_reportsFailedAllocation(void) {
    struct sig_AllocatorHeap fullHeap = {.length = 0, .memory = NULL};
    struct sig_Allocator fullAllocator = {
        .impl = &sig_TLSFAllocatorImpl,
        .heap = &fullHeap
    };
    struct sig_ReverbBuilder builder;
    sig_ReverbBuilder_init(&builder, &allocator, context, &status);
    builder.allocator = &fullAllocator;

    TEST_ASSERT_NULL(sig_ReverbBuilder_addSignal(&builder, &sig_dsp_Mul_spec,
        NULL, 0));
    TEST_ASSERT_EQUAL(SIG_ERROR_OUT_OF_MEMORY, status.result);
}

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_sig_ReverbBuilder_add_bindsByName);
    RUN_TEST(test_sig_ReverbBuilder_add_bindsInputsToValues);
    RUN_TEST(test_sig_ReverbBuilder_add_reportsUnknownNames);
    RUN_TEST(test_sig_ReverbBuilder_add_reportsParametersBoundToOutputs);
    RUN_TEST(test_sig_ReverbBuilder_add_reportsTooManySignals);
    RUN_TEST(test_sig_dsp_Schroeder1961Reverb_original);
    RUN_TEST(test_sig_dsp_Schroeder1961Reverb_size);
    RUN_TEST(test_sig_dsp_Schroeder1961Reverb_decay);
    RUN_TEST(test_sig_dsp_Schroeder1962Reverb_original);
    RUN_TEST(test_sig_dsp_Schroeder1962Reverb_loopOnly);
    RUN_TEST(test_sig_dsp_Schroeder1962Reverb_equallyLoudAtAnyDecay);
    RUN_TEST(test_sig_dsp_Schroeder1962Reverb_size);
    RUN_TEST(test_sig_dsp_Schroeder1962Reverb_minimumSize);
    RUN_TEST(test_sig_dsp_DodgeJerseReverb_original);
    RUN_TEST(test_sig_dsp_DodgeJerseReverb_invertsRightChannel);
    RUN_TEST(test_sig_dsp_DodgeJerseReverb_sizeKeepsDecayTime);
    RUN_TEST(test_sig_dsp_DodgeJerseReverb_decay);
    RUN_TEST(test_sig_dsp_DodgeJerseReverb_tracksOctaves);
    RUN_TEST(test_sig_dsp_Chowning1972Reverb_original);
    RUN_TEST(test_sig_dsp_Chowning1972Reverb_hasDifferentStereoMixes);
    RUN_TEST(test_sig_dsp_Chowning1972Reverb_sizeAndDecay);
    RUN_TEST(test_sig_dsp_Chowning1972Reverb_tracksOctaves);
    RUN_TEST(test_sig_dsp_JCRev_original);
    RUN_TEST(test_sig_dsp_JCRev_sizeAndDecay);
    RUN_TEST(test_sig_dsp_JCRev_tracksOctaves);
    RUN_TEST(test_sig_dsp_Moorer1979Reverb_original);
    RUN_TEST(test_sig_dsp_Moorer1979Reverb_size);
    RUN_TEST(test_sig_dsp_Moorer1979Reverb_decay);
    RUN_TEST(test_sig_dsp_Moorer1979Reverb_tracksOctaves);
    RUN_TEST(test_sig_dsp_Reverb_level);
    RUN_TEST(test_sig_dsp_Reverb_reset_silencesReverb);
    RUN_TEST(test_sig_dsp_Reverb_reset_restartsReverb);
    RUN_TEST(test_sig_dsp_ReverbSelector_outputsFirstReverb);
    RUN_TEST(test_sig_dsp_ReverbSelector_crossfades);
    RUN_TEST(test_sig_dsp_ReverbSelector_finishesFadeBeforeNext);
    RUN_TEST(test_sig_dsp_ReverbSelector_ignoresInvalidSelections);
    RUN_TEST(test_sig_dsp_ReverbSelector_waitsForReverbToClear);
    RUN_TEST(test_sig_dsp_ReverbSelector_clearsPreviousSound);
    RUN_TEST(test_sig_dsp_ReverbSelector_evaluatesOnlySelectedReverb);
    RUN_TEST(test_sig_dsp_ReverbControls_initialValues);
    RUN_TEST(test_sig_dsp_ReverbControls_turningSelects);
    RUN_TEST(test_sig_dsp_ReverbControls_pressingTogglesOriginal);
    RUN_TEST(test_sig_dsp_ReverbControls_pressingAndTurningMixes);
    RUN_TEST(test_sig_dsp_DodgeJerseReverb_equallyLoud);
    RUN_TEST(test_sig_dsp_Chowning1972Reverb_equallyLoud);
    RUN_TEST(test_sig_dsp_JCRev_equallyLoud);
    RUN_TEST(test_sig_dsp_Moorer1979Reverb_equallyLoudAtAnyDecay);
    RUN_TEST(test_sig_dsp_Reverb_levelsMatch);
    RUN_TEST(test_sig_dsp_ReverbControls_glidesToOriginal);
    RUN_TEST(test_sig_dsp_ReverbSelector_startsReverbWithoutClick);
    RUN_TEST(test_sig_dsp_FeedbackGain_spec);
    RUN_TEST(test_sig_dsp_EqualLoudness_spec);
    RUN_TEST(test_sig_dsp_Schroeder1962ReverbMixer_spec);
    RUN_TEST(test_sig_dsp_Reverb_spec);
    RUN_TEST(test_sig_dsp_ReverbSelector_spec);
    RUN_TEST(test_sig_dsp_ReverbSelector_isSilentWithoutReverbs);
    RUN_TEST(test_sig_dsp_ReverbControls_spec);
    RUN_TEST(test_sig_ReverbBuilder_addDelayLine_reportsFailedAllocation);
    RUN_TEST(test_sig_ReverbBuilder_addSignal_reportsFailedAllocation);

    return UNITY_END();
}
