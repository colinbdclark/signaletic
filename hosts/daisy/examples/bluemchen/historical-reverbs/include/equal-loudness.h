#ifndef SIGNALETIC_EQUAL_LOUDNESS_H
#define SIGNALETIC_EQUAL_LOUDNESS_H

#ifdef __cplusplus
extern "C" {
#endif

#include <libsignaletic.h>

struct sig_dsp_EqualLoudness_Inputs {
    /**
     * @brief The input of the feedback loop.
     */
    float_array_ptr source;

    /**
     * @brief The gain of the feedback loop, between >= 0 and < 1.
     */
    float_array_ptr gain;
};

struct sig_dsp_EqualLoudness_Parameters {
    /**
     * @brief The feedback gain to match the loudness of.
     *
     * At this gain, the source won't be scaled.
     */
    float originalGain;
};

/**
 * @brief Scales the input of a feedback loop so that the loop is equally loud
 * at any gain.
 *
 * A loop with a gain of g multiplies the power of its input by 1 / (1 - g^2).
 */
struct sig_dsp_EqualLoudness {
    struct sig_dsp_Signal signal;
    struct sig_dsp_EqualLoudness_Inputs inputs;
    struct sig_dsp_EqualLoudness_Parameters parameters;
    struct sig_dsp_Signal_SingleMonoOutput outputs;
};

/**
 * @brief The specification of sig_dsp_EqualLoudness.
 */
extern const struct sig_spec_Signal sig_dsp_EqualLoudness_spec;

/**
 * @brief Creates an EqualLoudness Signal.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @return the new Signal
 */
struct sig_dsp_EqualLoudness* sig_dsp_EqualLoudness_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context);

/**
 * @brief Initialises an EqualLoudness Signal.
 *
 * @param signal the Signal to initialise
 * @param context the signal context
 */
void sig_dsp_EqualLoudness_init(void* signal,
    struct sig_SignalContext* context);

/**
 * @brief Generates a block of samples.
 *
 * @param signal the EqualLoudness Signal
 */
void sig_dsp_EqualLoudness_generate(void* signal);

/**
 * @brief Frees an EqualLoudness Signal.
 *
 * @param allocator the allocator used to create the Signal
 * @param self the Signal to free
 */
void sig_dsp_EqualLoudness_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_EqualLoudness* self);

static const struct sig_spec_Port sig_dsp_EqualLoudness_inputs[] = {
    sig_spec_INPUT(sig_dsp_EqualLoudness, source, 0.0f),
    sig_spec_INPUT(sig_dsp_EqualLoudness, gain, 0.0f),
    sig_spec_PARAMETER(sig_dsp_EqualLoudness, originalGain, 0.0f)
};

static const struct sig_spec_Port sig_dsp_EqualLoudness_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_EqualLoudness, main)
};

const struct sig_spec_Signal sig_dsp_EqualLoudness_spec = {
    .name = "sig.dsp.equalLoudness",
    .size = sizeof(struct sig_dsp_EqualLoudness),
    .inputs = sig_dsp_EqualLoudness_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_EqualLoudness_inputs),
    .outputs = sig_dsp_EqualLoudness_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_EqualLoudness_outputs),
    .init = sig_dsp_EqualLoudness_init,
    .generate = sig_dsp_EqualLoudness_generate
};

struct sig_dsp_EqualLoudness* sig_dsp_EqualLoudness_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context) {
    return (struct sig_dsp_EqualLoudness*) sig_spec_newSignal(allocator,
        context, &sig_dsp_EqualLoudness_spec, NULL);
}

void sig_dsp_EqualLoudness_init(void* signal,
    struct sig_SignalContext* context) {
    sig_spec_initSignal(signal, context, &sig_dsp_EqualLoudness_spec);
}

void sig_dsp_EqualLoudness_generate(void* signal) {
    struct sig_dsp_EqualLoudness* self =
        (struct sig_dsp_EqualLoudness*) signal;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float originalGain = self->parameters.originalGain;
    const float originalPower = 1.0f - originalGain * originalGain;
    const float* SIG_RESTRICT source = FLOAT_ARRAY(self->inputs.source);
    const float* SIG_RESTRICT gain = FLOAT_ARRAY(self->inputs.gain);
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);

    for (size_t i = 0; i < blockSize; i++) {
        float power = 1.0f - gain[i] * gain[i];
        out[i] = source[i] * sqrtf(power / originalPower);
    }
}

void sig_dsp_EqualLoudness_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_EqualLoudness* self) {
    sig_spec_destroySignal(allocator, self);
}

#ifdef __cplusplus
}
#endif

#endif
