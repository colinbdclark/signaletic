#ifndef SIGNALETIC_REVERB_DODGE_JERSE_H
#define SIGNALETIC_REVERB_DODGE_JERSE_H

#ifdef __cplusplus
extern "C" {
#endif

#include "reverb.h"

/**
 * @brief Creates Schroeder's reverb of parallel combs and series allpasses.
 *
 * The delay times and decay time are from Dodge and Jerse, "Computer Music".
 * Each comb has a low-pass filter in its feedback loop. The size input scales
 * only the combs.
 *
 * @param allocator the allocator for the reverb and its Signals
 * @param delayLineAllocator the allocator for the delay lines
 * @param context the signal context
 * @param status the result. See sig_ReverbBuilder_init().
 * @return the new reverb
 */
struct sig_dsp_Reverb* sig_dsp_DodgeJerseReverb_new(
    struct sig_Allocator* allocator, struct sig_Allocator* delayLineAllocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    struct sig_ReverbBuilder builder;
    sig_ReverbBuilder_init(&builder, allocator, delayLineAllocator, context,
        status);
    struct sig_dsp_Reverb* self = builder.reverb;
    float_array_ptr size = self->sharedInputs.size;
    float_array_ptr fixedSize = context->unity->outputs.main;
    float lpfCoefficient = 0.55f;

    float_array_ptr decayTime = sig_ReverbBuilder_addScaleOffset(&builder,
        self->sharedInputs.decay, 2.0f, 0.0f);

    // The mean of the original comb gains.
    float originalGain = 0.878f;
    float_array_ptr loopGain = sig_ReverbBuilder_addDecayGain(&builder,
        originalGain, size);
    float_array_ptr source = sig_ReverbBuilder_addEqualLoudness(&builder,
        self->sharedInputs.source, loopGain, originalGain);

    float_array_ptr c1 = sig_ReverbBuilder_addDecayingComb(&builder, source,
        0.0297f, size, decayTime, lpfCoefficient);
    float_array_ptr c2 = sig_ReverbBuilder_addDecayingComb(&builder, source,
        0.0371f, size, decayTime, lpfCoefficient);
    float_array_ptr c3 = sig_ReverbBuilder_addDecayingComb(&builder, source,
        0.0411f, size, decayTime, lpfCoefficient);
    float_array_ptr c4 = sig_ReverbBuilder_addDecayingComb(&builder, source,
        0.0437f, size, decayTime, lpfCoefficient);
    float_array_ptr sum = sig_ReverbBuilder_addBinaryOp(&builder,
        &sig_dsp_Add_spec, c1, c2);
    sum = sig_ReverbBuilder_addBinaryOp(&builder, &sig_dsp_Add_spec, sum, c3);
    sum = sig_ReverbBuilder_addBinaryOp(&builder, &sig_dsp_Add_spec, sum, c4);
    float_array_ptr combs = sig_ReverbBuilder_addScaleOffset(&builder, sum,
        0.2f, 0.0f);

    float_array_ptr g = sig_ReverbBuilder_addConstant(&builder, 0.7f);
    float_array_ptr ap1 = sig_ReverbBuilder_addAllpass(&builder, combs,
        0.005f, fixedSize, g);
    float_array_ptr ap2 = sig_ReverbBuilder_addAllpass(&builder, ap1,
        0.0017f, fixedSize, g);

    self->parameters.level = 0.61f;
    self->outputs.decayValue = decayTime;
    self->left = ap2;
    self->right = sig_ReverbBuilder_addScaleOffset(&builder, ap2, -1.0f, 0.0f);

    return self;
}

#ifdef __cplusplus
}
#endif

#endif
