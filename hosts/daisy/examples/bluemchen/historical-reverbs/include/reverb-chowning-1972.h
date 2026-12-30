#ifndef SIGNALETIC_REVERB_CHOWNING_1972_H
#define SIGNALETIC_REVERB_CHOWNING_1972_H

#ifdef __cplusplus
extern "C" {
#endif

#include "reverb.h"

/**
 * @brief Creates John Chowning's 1972 reverb of series allpasses and parallel
 * combs.
 *
 * The delay times and gains are from the RV instrument in Chowning's MUSIC 10
 * source code, which specifies delay times in samples at 25 kHz. The comb
 * gains of 0.802, 0.773, 0.753, and 0.733 give a decay time of 2 seconds.
 * https://www.saildart.org/SECT[JC1,MUS]
 * https://ccrma.stanford.edu/~jos/pasp/Schroeder_Reverberators.html
 *
 * RV has four output channels. The left channel here is RV's channel A, which
 * is the sum of the combs. The right channel is RV's channel C, which inverts
 * the first and third combs. Channels B and D are inverted copies of A and C.
 *
 * @param allocator the allocator for the reverb and its Signals
 * @param delayLineAllocator the allocator for the delay lines
 * @param context the signal context
 * @param status the result. See sig_ReverbBuilder_init().
 * @return the new reverb
 */
struct sig_dsp_Reverb* sig_dsp_Chowning1972Reverb_new(
    struct sig_Allocator* allocator, struct sig_Allocator* delayLineAllocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    struct sig_ReverbBuilder builder;
    sig_ReverbBuilder_init(&builder, allocator, delayLineAllocator, context,
        status);
    struct sig_dsp_Reverb* self = builder.reverb;
    float_array_ptr size = self->sharedInputs.size;

    float_array_ptr decayTime = sig_ReverbBuilder_addScaleOffset(&builder,
        self->sharedInputs.decay, 2.0f, 0.0f);

    // The mean of the original comb gains.
    float originalGain = 0.765f;
    float_array_ptr loopGain = sig_ReverbBuilder_addDecayGain(&builder,
        originalGain, size);
    float_array_ptr source = sig_ReverbBuilder_addEqualLoudness(&builder,
        self->sharedInputs.source, loopGain, originalGain);

    float_array_ptr g = sig_ReverbBuilder_addConstant(&builder, 0.7f);
    float_array_ptr ap1 = sig_ReverbBuilder_addAllpass(&builder,
        source, 0.01388f, size, g);
    float_array_ptr ap2 = sig_ReverbBuilder_addAllpass(&builder, ap1,
        0.00452f, size, g);
    float_array_ptr ap3 = sig_ReverbBuilder_addAllpass(&builder, ap2,
        0.00148f, size, g);

    float_array_ptr c1 = sig_ReverbBuilder_addDecayingComb(&builder, ap3,
        0.06404f, size, decayTime, 0.0f);
    float_array_ptr c2 = sig_ReverbBuilder_addDecayingComb(&builder, ap3,
        0.07468f, size, decayTime, 0.0f);
    float_array_ptr c3 = sig_ReverbBuilder_addDecayingComb(&builder, ap3,
        0.08212f, size, decayTime, 0.0f);
    float_array_ptr c4 = sig_ReverbBuilder_addDecayingComb(&builder, ap3,
        0.09004f, size, decayTime, 0.0f);

    float_array_ptr odd = sig_ReverbBuilder_addBinaryOp(&builder,
        &sig_dsp_Add_spec, c1, c3);
    float_array_ptr even = sig_ReverbBuilder_addBinaryOp(&builder,
        &sig_dsp_Add_spec, c2, c4);
    float_array_ptr left = sig_ReverbBuilder_addBinaryOp(&builder,
        &sig_dsp_Add_spec, even, odd);
    float_array_ptr right = sig_ReverbBuilder_addBinaryOp(&builder,
        &sig_dsp_Sub_spec, even, odd);

    self->parameters.level = 0.8f;
    self->outputs.decayValue = decayTime;
    self->left = sig_ReverbBuilder_addScaleOffset(&builder, left, 0.2f, 0.0f);
    self->right = sig_ReverbBuilder_addScaleOffset(&builder, right, 0.2f,
        0.0f);

    return self;
}

#ifdef __cplusplus
}
#endif

#endif
