#ifndef SIGNALETIC_DYNAMIC_SCALE_OFFSET_H
#define SIGNALETIC_DYNAMIC_SCALE_OFFSET_H

#include <libsignaletic.h>

struct sig_dsp_DynamicScaleOffset_Inputs {
    float_array_ptr source;
    float_array_ptr scale;
    float_array_ptr offset;
};

/**
 * @brief Scales and offsets a signal with other signals.
 */
struct sig_dsp_DynamicScaleOffset {
    struct sig_Signal signal;
    struct sig_dsp_DynamicScaleOffset_Inputs inputs;
    struct sig_Signal_SingleMonoOutput outputs;
};

/**
 * @brief The specification of sig_dsp_DynamicScaleOffset.
 */
extern const struct sig_spec_Signal sig_dsp_DynamicScaleOffset_spec;

/**
 * @brief Creates a new DynamicScaleOffset Signal.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @return the new Signal, or NULL if an allocation fails
 */
struct sig_dsp_DynamicScaleOffset* sig_dsp_DynamicScaleOffset_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context);

/**
 * @brief Initialises a DynamicScaleOffset Signal.
 *
 * @param signal the Signal to initialise
 * @param context the signal context
 */
void sig_dsp_DynamicScaleOffset_init(void* signal,
    struct sig_SignalContext* context);

/**
 * @brief Generates a block of output.
 *
 * @param signal the Signal
 */
void sig_dsp_DynamicScaleOffset_generate(void* signal);

/**
 * @brief Frees a DynamicScaleOffset Signal.
 *
 * @param allocator the allocator used to create the Signal
 * @param self the Signal to free
 */
void sig_dsp_DynamicScaleOffset_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_DynamicScaleOffset* self);

static const struct sig_spec_Port sig_dsp_DynamicScaleOffset_inputs[] = {
    sig_spec_INPUT(sig_dsp_DynamicScaleOffset, source, 0.0f),
    sig_spec_INPUT(sig_dsp_DynamicScaleOffset, scale, 1.0f),
    sig_spec_INPUT(sig_dsp_DynamicScaleOffset, offset, 0.0f)
};

static const struct sig_spec_Port sig_dsp_DynamicScaleOffset_outputs[] = {
    sig_spec_OUTPUT(sig_dsp_DynamicScaleOffset, main)
};

const struct sig_spec_Signal sig_dsp_DynamicScaleOffset_spec = {
    .name = "sig.dsp.dynamicScaleOffset",
    .size = sizeof(struct sig_dsp_DynamicScaleOffset),
    .inputs = sig_dsp_DynamicScaleOffset_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_dsp_DynamicScaleOffset_inputs),
    .outputs = sig_dsp_DynamicScaleOffset_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_dsp_DynamicScaleOffset_outputs),
    .init = sig_dsp_DynamicScaleOffset_init,
    .generate = sig_dsp_DynamicScaleOffset_generate
};

struct sig_dsp_DynamicScaleOffset* sig_dsp_DynamicScaleOffset_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context) {
    return (struct sig_dsp_DynamicScaleOffset*) sig_Signal_new(allocator,
        context, &sig_dsp_DynamicScaleOffset_spec, NULL);
}

void sig_dsp_DynamicScaleOffset_init(void* signal,
    struct sig_SignalContext* context) {
    sig_Signal_init(signal, context, &sig_dsp_DynamicScaleOffset_spec);
}

void sig_dsp_DynamicScaleOffset_generate(void* signal) {
    struct sig_dsp_DynamicScaleOffset* self =
        (struct sig_dsp_DynamicScaleOffset*) signal;
    const size_t blockSize = self->signal.audioSettings->blockSize;
    const float* SIG_RESTRICT source = FLOAT_ARRAY(self->inputs.source);
    const float* SIG_RESTRICT scale = FLOAT_ARRAY(self->inputs.scale);
    const float* SIG_RESTRICT offset = FLOAT_ARRAY(self->inputs.offset);
    float* SIG_RESTRICT out = FLOAT_ARRAY(self->outputs.main);

    for (size_t i = 0; i < blockSize; i++) {
        out[i] = source[i] * scale[i] + offset[i];
    }
}

void sig_dsp_DynamicScaleOffset_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_DynamicScaleOffset* self) {
    sig_Signal_destroy(allocator, self);
}

#endif /* SIGNALETIC_DYNAMIC_SCALE_OFFSET_H */
