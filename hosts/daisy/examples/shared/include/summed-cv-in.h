#ifndef SIGNALETIC_SUMMED_CV_IN_H
#define SIGNALETIC_SUMMED_CV_IN_H

#include <libsignaletic.h>
#include "../../../include/signaletic-host.h"

struct sig_host_SummedCVIn_Parameters {
    /**
     * @brief The scale applied to the left control's value.
     */
    float leftScale;

    /**
     * @brief The offset added to the left control's scaled value.
     */
    float leftOffset;

    /**
     * @brief The index of the left control in the hardware interface.
     */
    float leftControl;

    /**
     * @brief The scale applied to the right control's value.
     */
    float rightScale;

    /**
     * @brief The offset added to the right control's scaled value.
     */
    float rightOffset;

    /**
     * @brief The index of the right control in the hardware interface.
     */
    float rightControl;
};

/**
 * @brief Reads two control voltage inputs or knobs and adds them together.
 */
struct sig_host_SummedCVIn {
    struct sig_Signal signal;
    struct sig_host_SummedCVIn_Parameters parameters;
    struct sig_Signal_SingleMonoOutput outputs;
    struct sig_host_HardwareInterface* hardware;
};

/**
 * @brief The specification of sig_host_SummedCVIn.
 */
extern const struct sig_spec_Signal sig_host_SummedCVIn_spec;

/**
 * @brief Creates a new SummedCVIn.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_host_SummedCVIn* sig_host_SummedCVIn_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Resets the state of a SummedCVIn.
 *
 * @param signal the Signal
 * @param context the signal context
 */
void sig_host_SummedCVIn_reset(void* signal, struct sig_SignalContext* context);

/**
 * @brief Generates a block of output.
 *
 * @param signal the Signal
 */
void sig_host_SummedCVIn_generate(void* signal);

/**
 * @brief Frees a SummedCVIn.
 *
 * @param allocator the allocator used to create the Signal
 * @param self the Signal to free
 */
void sig_host_SummedCVIn_destroy(struct sig_Allocator* allocator,
    struct sig_host_SummedCVIn* self);

static const struct sig_spec_Port sig_host_SummedCVIn_inputs[] = {
    sig_spec_PARAMETER(sig_host_SummedCVIn, leftScale, 1.0f),
    sig_spec_PARAMETER(sig_host_SummedCVIn, leftOffset, 0.0f),
    sig_spec_PARAMETER(sig_host_SummedCVIn, leftControl, 0.0f),
    sig_spec_PARAMETER(sig_host_SummedCVIn, rightScale, 1.0f),
    sig_spec_PARAMETER(sig_host_SummedCVIn, rightOffset, 0.0f),
    sig_spec_PARAMETER(sig_host_SummedCVIn, rightControl, 0.0f)
};

static const struct sig_spec_Port sig_host_SummedCVIn_outputs[] = {
    sig_spec_OUTPUT(sig_host_SummedCVIn, main)
};

const struct sig_spec_Signal sig_host_SummedCVIn_spec = {
    .name = "sig.host.summedCVIn",
    .size = sizeof(struct sig_host_SummedCVIn),
    .inputs = sig_host_SummedCVIn_inputs,
    .numInputs = sig_spec_NUM_PORTS(sig_host_SummedCVIn_inputs),
    .outputs = sig_host_SummedCVIn_outputs,
    .numOutputs = sig_spec_NUM_PORTS(sig_host_SummedCVIn_outputs),
    .reset = sig_host_SummedCVIn_reset,
    .generate = sig_host_SummedCVIn_generate
};

struct sig_host_SummedCVIn* sig_host_SummedCVIn_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status) {
    return (struct sig_host_SummedCVIn*) sig_Signal_new(allocator, context,
        &sig_host_SummedCVIn_spec, status);
}

void sig_host_SummedCVIn_reset(void* signal,
    struct sig_SignalContext* context) {
    struct sig_host_SummedCVIn* self = (struct sig_host_SummedCVIn*) signal;
    if (self->hardware == NULL) {
        self->hardware = &sig_host_emptyHardwareInterface;
    }
}

void sig_host_SummedCVIn_generate(void* signal) {
    struct sig_host_SummedCVIn* self = (struct sig_host_SummedCVIn*) signal;
    const struct sig_host_HardwareInterface* hardware = self->hardware;
    const struct sig_host_SummedCVIn_Parameters parameters = self->parameters;
    const float left = sig_host_readControl(hardware->adcChannels,
        hardware->numADCChannels, parameters.leftControl);
    const float right = sig_host_readControl(hardware->adcChannels,
        hardware->numADCChannels, parameters.rightControl);

    sig_fillWithValue(self->outputs.main,
        self->signal.audioSettings->blockSize,
        (left * parameters.leftScale + parameters.leftOffset) +
        (right * parameters.rightScale + parameters.rightOffset));
}

void sig_host_SummedCVIn_destroy(struct sig_Allocator* allocator,
    struct sig_host_SummedCVIn* self) {
    sig_Signal_destroy(allocator, self);
}

#endif /* SIGNALETIC_SUMMED_CV_IN_H */
