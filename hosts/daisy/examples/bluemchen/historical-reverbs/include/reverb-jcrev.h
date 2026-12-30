#ifndef SIGNALETIC_REVERB_JCREV_H
#define SIGNALETIC_REVERB_JCREV_H

#ifdef __cplusplus
extern "C" {
#endif

#include "reverb.h"

/**
 * @brief Creates John Chowning's JCRev, a reverb of series allpasses and
 * parallel combs.
 *
 * The delay times and gains are from Julius O. Smith, "A Schroeder Reverb
 * called JCRev", and from Common Lisp Music's jcrev instrument. Neither
 * specifies the sample rate used. The delay times here assume 44.1 kHz.
 * https://ccrma.stanford.edu/~jos/Reverb/A_Schroeder_Reverberator_called.html
 * https://github.com/radiganm/clm/blob/master/jcrev.ins
 *
 * The comb gains of 0.742, 0.733, 0.715, and 0.697 give a decay time of 2.52
 * seconds. The size input doesn't scale the delays that follow the combs.
 *
 * @param allocator the allocator for the reverb and its Signals
 * @param delayLineAllocator the allocator for the delay lines
 * @param context the signal context
 * @param status the result. See sig_ReverbBuilder_init().
 * @return the new reverb
 */
struct sig_dsp_Reverb* sig_dsp_JCRev_new(struct sig_Allocator* allocator,
    struct sig_Allocator* delayLineAllocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    struct sig_ReverbBuilder builder;
    sig_ReverbBuilder_init(&builder, allocator, delayLineAllocator, context,
        status);
    struct sig_dsp_Reverb* self = builder.reverb;
    float_array_ptr size = self->sharedInputs.size;
    float_array_ptr fixedSize = context->unity->outputs.main;

    float_array_ptr decayTime = sig_ReverbBuilder_addScaleOffset(&builder,
        self->sharedInputs.decay, 2.52f, 0.0f);

    // The mean of the original comb gains.
    float originalGain = 0.722f;
    float_array_ptr loopGain = sig_ReverbBuilder_addDecayGain(&builder,
        originalGain, size);
    float_array_ptr source = sig_ReverbBuilder_addEqualLoudness(&builder,
        self->sharedInputs.source, loopGain, originalGain);

    float_array_ptr g = sig_ReverbBuilder_addConstant(&builder, -0.7f);
    float_array_ptr ap1 = sig_ReverbBuilder_addAllpass(&builder,
        source, 0.02383f, size, g);
    float_array_ptr ap2 = sig_ReverbBuilder_addAllpass(&builder, ap1,
        0.00764f, size, g);
    float_array_ptr ap3 = sig_ReverbBuilder_addAllpass(&builder, ap2,
        0.00256f, size, g);

    float_array_ptr c1 = sig_ReverbBuilder_addDecayingComb(&builder, ap3,
        0.10882f, size, decayTime, 0.0f);
    float_array_ptr c2 = sig_ReverbBuilder_addDecayingComb(&builder, ap3,
        0.11336f, size, decayTime, 0.0f);
    float_array_ptr c3 = sig_ReverbBuilder_addDecayingComb(&builder, ap3,
        0.12243f, size, decayTime, 0.0f);
    float_array_ptr c4 = sig_ReverbBuilder_addDecayingComb(&builder, ap3,
        0.13154f, size, decayTime, 0.0f);
    float_array_ptr sum = sig_ReverbBuilder_addBinaryOp(&builder,
        &sig_dsp_Add_spec, c1, c2);
    sum = sig_ReverbBuilder_addBinaryOp(&builder, &sig_dsp_Add_spec, sum, c3);
    sum = sig_ReverbBuilder_addBinaryOp(&builder, &sig_dsp_Add_spec, sum, c4);
    float_array_ptr combs = sig_ReverbBuilder_addScaleOffset(&builder, sum,
        0.2f, 0.0f);

    self->parameters.level = 0.86f;
    self->outputs.decayValue = decayTime;
    self->left = sig_ReverbBuilder_addDelay(&builder, combs, 0.046f,
        fixedSize);
    self->right = sig_ReverbBuilder_addDelay(&builder, combs, 0.057f,
        fixedSize);

    return self;
}

#ifdef __cplusplus
}
#endif

#endif
