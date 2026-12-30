#ifndef SIGNALETIC_REVERB_SCHROEDER_1962_H
#define SIGNALETIC_REVERB_SCHROEDER_1962_H

#ifdef __cplusplus
extern "C" {
#endif

#include "reverb.h"

// The outer delay has to be longer than a block because it is part of
// a feedback loop.
#define sig_dsp_Schroeder1962Reverb_MIN_DELAY_TIME 0.0011f

struct sig_dsp_Schroeder1962ReverbMixer_Inputs {
    /**
     * @brief The reverb's source input.
     */
    float_array_ptr source;

    /**
     * @brief The output of the feedback loop.
     */
    float_array_ptr loop;

    /**
     * @brief The gain of the feedback loop.
     */
    float_array_ptr g;

    /**
     * @brief The level of the source in the output, from 0 for none to 1 for
     * the level specified by Schroeder.
     */
    float_array_ptr sourceLevel;
};

/**
 * @brief Mixes the feedback loop with its source.
 *
 * Schroeder specifies a mix of (1 - g^2) * loop - g * source, which gives the
 * reverb a flat frequency response. The output is inverted to avoid cancelling
 * the dry signal when it is mixed with the reverb.
 *
 * Without the source, the loop has a gain of sqrt(1 - g^2) so that the reverb
 * is equally loud at any g.
 */
struct sig_dsp_Schroeder1962ReverbMixer {
    struct sig_dsp_Signal signal;
    struct sig_dsp_Schroeder1962ReverbMixer_Inputs inputs;
    struct sig_dsp_Signal_SingleMonoOutput outputs;
};

/**
 * @brief The specification of sig_dsp_Schroeder1962ReverbMixer.
 */
extern const struct sig_spec_Signal sig_dsp_Schroeder1962ReverbMixer_spec;

/**
 * @brief Creates a Schroeder1962ReverbMixer Signal.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @return the new Signal
 */
struct sig_dsp_Schroeder1962ReverbMixer* sig_dsp_Schroeder1962ReverbMixer_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context);

/**
 * @brief Initialises a Schroeder1962ReverbMixer Signal.
 *
 * @param signal the Signal to initialise
 * @param context the signal context
 */
void sig_dsp_Schroeder1962ReverbMixer_init(void* signal,
    struct sig_SignalContext* context);

/**
 * @brief Generates a block of samples.
 *
 * @param signal the Schroeder1962ReverbMixer Signal
 */
void sig_dsp_Schroeder1962ReverbMixer_generate(void* signal);

/**
 * @brief Frees a Schroeder1962ReverbMixer Signal.
 *
 * @param allocator the allocator used to create the Signal
 * @param self the Signal to free
 */
void sig_dsp_Schroeder1962ReverbMixer_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Schroeder1962ReverbMixer* self);

/**
 * @brief Creates Schroeder's 1962 reverb of series allpasses inside a feedback
 * loop.
 *
 * The outer delay time and gain are from Schroeder,
 * "Natural Sounding Artificial Reverberation", 1962. The allpass delay times
 * and gains are from Schroeder and Logan, "'Colorless' Artificial
 * Reverberation", 1961.
 *
 * The size input scales only the outer delay.
 *
 * @param allocator the allocator for the reverb and its Signals
 * @param delayLineAllocator the allocator for the delay lines
 * @param context the signal context
 * @param status the result. See sig_ReverbBuilder_init().
 * @return the new reverb
 */
struct sig_dsp_Reverb* sig_dsp_Schroeder1962Reverb_new(
    struct sig_Allocator* allocator, struct sig_Allocator* delayLineAllocator,
    struct sig_SignalContext* context, struct sig_Status* status);

static const struct sig_spec_Port sig_dsp_Schroeder1962ReverbMixer_inputs[] = {
    sig_spec_INPUT(sig_dsp_Schroeder1962ReverbMixer, source, 0.0f),
    sig_spec_INPUT(sig_dsp_Schroeder1962ReverbMixer, loop, 0.0f),
    sig_spec_INPUT(sig_dsp_Schroeder1962ReverbMixer, g, 0.0f),
    sig_spec_INPUT(sig_dsp_Schroeder1962ReverbMixer, sourceLevel, 0.0f)
};

static const struct sig_spec_Port sig_dsp_Schroeder1962ReverbMixer_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_Schroeder1962ReverbMixer, main)
};

const struct sig_spec_Signal sig_dsp_Schroeder1962ReverbMixer_spec = {
    .name = "sig.dsp.schroeder1962ReverbMixer",
    .size = sizeof(struct sig_dsp_Schroeder1962ReverbMixer),
    .inputs = sig_dsp_Schroeder1962ReverbMixer_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_Schroeder1962ReverbMixer_inputs),
    .outputs = sig_dsp_Schroeder1962ReverbMixer_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_Schroeder1962ReverbMixer_outputs),
    .init = sig_dsp_Schroeder1962ReverbMixer_init,
    .generate = sig_dsp_Schroeder1962ReverbMixer_generate
};

struct sig_dsp_Schroeder1962ReverbMixer* sig_dsp_Schroeder1962ReverbMixer_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context) {
    return (struct sig_dsp_Schroeder1962ReverbMixer*) sig_spec_newSignal(
        allocator, context, &sig_dsp_Schroeder1962ReverbMixer_spec, NULL);
}

void sig_dsp_Schroeder1962ReverbMixer_init(void* signal,
    struct sig_SignalContext* context) {
    sig_spec_initSignal(signal, context,
        &sig_dsp_Schroeder1962ReverbMixer_spec);
}

void sig_dsp_Schroeder1962ReverbMixer_generate(void* signal) {
    struct sig_dsp_Schroeder1962ReverbMixer* self =
        (struct sig_dsp_Schroeder1962ReverbMixer*) signal;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float* SIG_RESTRICT source = FLOAT_ARRAY(self->inputs.source);
    const float* SIG_RESTRICT loop = FLOAT_ARRAY(self->inputs.loop);
    const float* SIG_RESTRICT gIn = FLOAT_ARRAY(self->inputs.g);
    const float* SIG_RESTRICT sourceLevelIn = FLOAT_ARRAY(
        self->inputs.sourceLevel);
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);

    for (size_t i = 0; i < blockSize; i++) {
        float g = gIn[i];
        float sourceLevel = sourceLevelIn[i];
        float originalLoopGain = 1.0f - g * g;
        float loopGain = sqrtf(originalLoopGain);
        loopGain += sourceLevel * (originalLoopGain - loopGain);
        out[i] = g * sourceLevel * source[i] - loopGain * loop[i];
    }
}

void sig_dsp_Schroeder1962ReverbMixer_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Schroeder1962ReverbMixer* self) {
    sig_spec_destroySignal(allocator, self);
}

struct sig_dsp_Reverb* sig_dsp_Schroeder1962Reverb_new(
    struct sig_Allocator* allocator, struct sig_Allocator* delayLineAllocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    struct sig_ReverbBuilder builder;
    sig_ReverbBuilder_init(&builder, allocator, delayLineAllocator, context,
        status);
    struct sig_dsp_Reverb* self = builder.reverb;
    float_array_ptr source = self->sharedInputs.source;
    float_array_ptr fixedSize = context->unity->outputs.main;

    float_array_ptr g = sig_ReverbBuilder_addDecayGain(&builder, 0.893f,
        fixedSize);
    float_array_ptr ohSeven = sig_ReverbBuilder_addConstant(&builder, 0.7f);
    float_array_ptr minusOhSeven = sig_ReverbBuilder_addConstant(&builder,
        -0.7f);

    struct sig_DelayLine* outerDelayLine = sig_ReverbBuilder_addDelayLine(
        &builder, 0.03f * sig_dsp_Reverb_MAX_SIZE);
    const struct sig_ReverbBinding outerDelayTimeBindings[] = {
        {"source", sig_ReverbBuilder_addDelayTime(&builder, 0.03f,
            self->sharedInputs.size)},
        {"min", NULL, sig_dsp_Schroeder1962Reverb_MIN_DELAY_TIME},
        {"max", NULL, 0.03f * sig_dsp_Reverb_MAX_SIZE}
    };
    const struct sig_ReverbBinding tapBindings[] = {
        {"source", source},
        {"delayTime", sig_ReverbBuilder_add(&builder, &sig_dsp_Clamp_spec,
            outerDelayTimeBindings, sig_NUM_BINDINGS(outerDelayTimeBindings))}
    };
    struct sig_dsp_Delay* tap = (struct sig_dsp_Delay*)
        sig_ReverbBuilder_addSignal(&builder, &sig_dsp_DelayTap_spec,
            tapBindings, sig_NUM_BINDINGS(tapBindings));
    tap->delayLine = outerDelayLine;

    float_array_ptr ap1 = sig_ReverbBuilder_addAllpass(&builder,
        tap->outputs.main, 0.1f, fixedSize, ohSeven);
    float_array_ptr ap2 = sig_ReverbBuilder_addAllpass(&builder,
        ap1, 0.068f, fixedSize, minusOhSeven);
    float_array_ptr ap3 = sig_ReverbBuilder_addAllpass(&builder,
        ap2, 0.06f, fixedSize, ohSeven);
    float_array_ptr ap4 = sig_ReverbBuilder_addAllpass(&builder,
        ap3, 0.0197f, fixedSize, ohSeven);
    float_array_ptr ap5 = sig_ReverbBuilder_addAllpass(&builder,
        ap4, 0.00585f, fixedSize, ohSeven);

    float_array_ptr feedback = sig_ReverbBuilder_addBinaryOp(&builder,
        &sig_dsp_Mul_spec, ap5, g);
    const struct sig_ReverbBinding writeBindings[] = {
        {"source", sig_ReverbBuilder_addBinaryOp(&builder, &sig_dsp_Add_spec,
            source, feedback)}
    };
    struct sig_dsp_DelayWrite* write = (struct sig_dsp_DelayWrite*)
        sig_ReverbBuilder_addSignal(&builder, &sig_dsp_DelayWrite_spec,
            writeBindings, sig_NUM_BINDINGS(writeBindings));
    write->delayLine = outerDelayLine;

    const struct sig_ReverbBinding mixerBindings[] = {
        {"source", source},
        {"loop", ap5},
        {"g", g},
        {"sourceLevel", self->sharedInputs.sourceLevel}
    };
    float_array_ptr mix = sig_ReverbBuilder_add(&builder,
        &sig_dsp_Schroeder1962ReverbMixer_spec, mixerBindings,
        sig_NUM_BINDINGS(mixerBindings));

    self->parameters.level = 0.5f;
    self->outputs.decayValue = g;
    self->left = mix;
    self->right = mix;

    return self;
}

#ifdef __cplusplus
}
#endif

#endif
