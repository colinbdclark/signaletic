#ifndef SIGNALETIC_REVERB_SCHROEDER_1961_H
#define SIGNALETIC_REVERB_SCHROEDER_1961_H

#ifdef __cplusplus
extern "C" {
#endif

#include "reverb.h"

/**
 * @brief Creates Schroeder and Logan's 1961 reverb of series allpasses.
 *
 * The delay times and gains are from Schroeder and Logan,
 * "'Colorless' Artificial Reverberation", 1961.
 * http://languagelog.ldc.upenn.edu/myl/Logan1961.pdf
 *
 * @param allocator the allocator for the reverb and its Signals
 * @param delayLineAllocator the allocator for the delay lines
 * @param context the signal context
 * @param status the result. See sig_ReverbBuilder_init().
 * @return the new reverb
 */
struct sig_dsp_Reverb* sig_dsp_Schroeder1961Reverb_new(
    struct sig_Allocator* allocator, struct sig_Allocator* delayLineAllocator,
    struct sig_SignalContext* context, struct sig_Status* status) {
    struct sig_ReverbBuilder builder;
    sig_ReverbBuilder_init(&builder, allocator, delayLineAllocator, context,
        status);
    struct sig_dsp_Reverb* self = builder.reverb;
    float_array_ptr size = self->sharedInputs.size;

    float_array_ptr g = sig_ReverbBuilder_addDecayGain(&builder, 0.7f,
        context->unity->outputs.main);
    float_array_ptr minusG = sig_ReverbBuilder_addScaleOffset(&builder, g,
        -1.0f, 0.0f);

    float_array_ptr ap1 = sig_ReverbBuilder_addAllpass(&builder,
        self->sharedInputs.source, 0.1f, size, g);
    float_array_ptr ap2 = sig_ReverbBuilder_addAllpass(&builder,
        ap1, 0.068f, size, minusG);
    float_array_ptr ap3 = sig_ReverbBuilder_addAllpass(&builder,
        ap2, 0.06f, size, g);
    float_array_ptr ap4 = sig_ReverbBuilder_addAllpass(&builder,
        ap3, 0.0197f, size, g);
    float_array_ptr ap5 = sig_ReverbBuilder_addAllpass(&builder,
        ap4, 0.00585f, size, g);

    self->parameters.level = 0.5f;
    self->outputs.decayValue = g;
    self->left = ap5;
    self->right = ap5;

    return self;
}

#ifdef __cplusplus
}
#endif

#endif
