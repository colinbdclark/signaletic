#ifndef SIGNALETIC_REVERB_MOORER_1979_H
#define SIGNALETIC_REVERB_MOORER_1979_H

#ifdef __cplusplus
extern "C" {
#endif

#include "reverb.h"
#include "../../../shared/include/multi-tap-delay.h"

#define sig_dsp_Moorer1979Reverb_NUM_EARLY_ECHOES 19

float sig_dsp_Moorer1979Reverb_earlyEchoTimeValues[
    sig_dsp_Moorer1979Reverb_NUM_EARLY_ECHOES] = {
    0.0f, 0.0043f, 0.0215f, 0.0225f,
    0.0268f, 0.0270f, 0.0298f, 0.0458f,
    0.0485f, 0.0572f, 0.0587f, 0.0595f,
    0.0612f, 0.0707f, 0.0708f, 0.0726f,
    0.0741f, 0.0753f, 0.0797f
};

struct sig_Buffer sig_dsp_Moorer1979Reverb_earlyEchoTimes = {
    .length = sig_dsp_Moorer1979Reverb_NUM_EARLY_ECHOES,
    .samples = (float_array_ptr) &sig_dsp_Moorer1979Reverb_earlyEchoTimeValues
};

float sig_dsp_Moorer1979Reverb_earlyEchoGainValues[
    sig_dsp_Moorer1979Reverb_NUM_EARLY_ECHOES] = {
    1.0f, 0.841f, 0.504f, 0.491f,
    0.379f, 0.380f, 0.346f, 0.289f,
    0.272f, 0.192f, 0.193f, 0.217f,
    0.181f, 0.180f, 0.181f, 0.176f,
    0.142f, 0.167f, 0.134f
};

struct sig_Buffer sig_dsp_Moorer1979Reverb_earlyEchoGains = {
    .length = sig_dsp_Moorer1979Reverb_NUM_EARLY_ECHOES,
    .samples = (float_array_ptr) &sig_dsp_Moorer1979Reverb_earlyEchoGainValues
};

/**
 * @brief Creates Moorer's reverb of early echoes, parallel combs, and an
 * allpass.
 *
 * The delay times and gains are from Moorer, "About This Reverberation
 * Business", 1979. One value, g, sets the feedback gain of every comb. The
 * paper's decay time formula, 0.366 / (1 - g), gives 2.15 seconds for the
 * original g of 0.83.
 *
 * The low-pass filter coefficients are the paper's values for 50 kHz, raised to
 * the power of 50/96, producing the same time constants for 96 kHz.
 *
 * The size input doesn't scale the allpass.
 *
 * @param allocator the allocator for the reverb and its Signals
 * @param delayLineAllocator the allocator for the delay lines
 * @param context the signal context
 * @param status the result. See sig_ReverbBuilder_init().
 * @return the new reverb
 */
struct sig_dsp_Reverb* sig_dsp_Moorer1979Reverb_new(
    struct sig_Allocator* allocator, struct sig_Allocator* delayLineAllocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    struct sig_ReverbBuilder builder;
    sig_ReverbBuilder_init(&builder, allocator, delayLineAllocator, context,
        status);
    struct sig_dsp_Reverb* self = builder.reverb;
    float_array_ptr size = self->sharedInputs.size;
    float_array_ptr fixedSize = context->unity->outputs.main;

    float originalGain = 0.83f;
    float_array_ptr g = sig_ReverbBuilder_addDecayGain(&builder, originalGain,
        size);

    struct sig_dsp_MultiTapDelay* echoes = sig_dsp_MultiTapDelay_new(allocator,
        context);
    echoes->delayLine = sig_ReverbBuilder_addDelayLine(&builder,
        0.0797f * sig_dsp_Reverb_MAX_SIZE);
    echoes->tapTimes = &sig_dsp_Moorer1979Reverb_earlyEchoTimes;
    echoes->tapGains = &sig_dsp_Moorer1979Reverb_earlyEchoGains;
    echoes->inputs.source = self->sharedInputs.source;
    echoes->inputs.timeScale = size;
    echoes->parameters.scale = 0.125f;
    sig_ReverbBuilder_append(&builder, &self->signals, echoes);
    float_array_ptr early = echoes->outputs.main;
    float_array_ptr source = sig_ReverbBuilder_addEqualLoudness(&builder,
        early, g, originalGain);

    float_array_ptr c1 = sig_ReverbBuilder_addComb(&builder, source, 0.05f,
        size, g, 0.67f);
    float_array_ptr c2 = sig_ReverbBuilder_addComb(&builder, source, 0.056f,
        size, g, 0.68f);
    float_array_ptr c3 = sig_ReverbBuilder_addComb(&builder, source, 0.061f,
        size, g, 0.70f);
    float_array_ptr c4 = sig_ReverbBuilder_addComb(&builder, source, 0.068f,
        size, g, 0.71f);
    float_array_ptr c5 = sig_ReverbBuilder_addComb(&builder, source, 0.072f,
        size, g, 0.72f);
    float_array_ptr c6 = sig_ReverbBuilder_addComb(&builder, source, 0.078f,
        size, g, 0.73f);
    float_array_ptr sum = sig_ReverbBuilder_addBinaryOp(&builder,
        &sig_dsp_Add_spec, c1, c2);
    sum = sig_ReverbBuilder_addBinaryOp(&builder, &sig_dsp_Add_spec, sum, c3);
    sum = sig_ReverbBuilder_addBinaryOp(&builder, &sig_dsp_Add_spec, sum, c4);
    sum = sig_ReverbBuilder_addBinaryOp(&builder, &sig_dsp_Add_spec, sum, c5);
    sum = sig_ReverbBuilder_addBinaryOp(&builder, &sig_dsp_Add_spec, sum, c6);
    float_array_ptr combs = sig_ReverbBuilder_addScaleOffset(&builder, sum,
        0.2f, 0.0f);

    float_array_ptr allpassGain = sig_ReverbBuilder_addConstant(&builder, 0.7f);
    float_array_ptr allpass = sig_ReverbBuilder_addAllpass(&builder, combs,
        0.006f, fixedSize, allpassGain);
    // Moorer delays the late reverb until the last early echo.
    float_array_ptr delayed = sig_ReverbBuilder_addDelay(&builder, allpass,
        0.0297f, size);
    float_array_ptr late = sig_ReverbBuilder_addScaleOffset(&builder, delayed,
        0.83f, 0.0f);
    float_array_ptr mix = sig_ReverbBuilder_addBinaryOp(&builder,
        &sig_dsp_Add_spec, early, late);

    self->parameters.level = 1.34f;
    self->outputs.decayValue = sig_ReverbBuilder_addScaleOffset(&builder,
        self->sharedInputs.decay, 2.15f, 0.0f);
    self->left = mix;
    self->right = mix;

    return self;
}

#ifdef __cplusplus
}
#endif

#endif
