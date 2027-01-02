#ifndef SIGNALETIC_HOST_H
#define SIGNALETIC_HOST_H

#ifdef __cplusplus
extern "C" {
#endif

#include <libsignaletic.h>
#include <stddef.h> // For size_t

struct sig_host_HardwareInterface;

typedef void (*sig_host_onEvaluateSignals)(
    size_t size,
    struct sig_host_HardwareInterface* hardware);

typedef void (*sig_host_afterEvaluateSignals)(
    size_t size,
    struct sig_host_HardwareInterface* hardware);

void sig_host_noOpAudioEventCallback(size_t size,
    struct sig_host_HardwareInterface* hardware);

struct sig_host_HardwareInterface {
    struct sig_SignalEvaluator* evaluator;

    sig_host_onEvaluateSignals onEvaluateSignals;
    sig_host_afterEvaluateSignals afterEvaluateSignals;

    void* userData;

    size_t numAudioInputChannels;
    float** audioInputChannels;

    size_t numAudioOutputChannels;
    float** audioOutputChannels;

    // TODO: Should these be sig_Buffers instead?
    size_t numADCChannels;
    float* adcChannels;

    size_t numDACChannels;
    float* dacChannels;

    size_t numGateInputs;
    float* gateInputs;

    float** gateInputBlocks;

    size_t numGPIOOutputs;
    float* gpioOutputs;

    size_t numToggles;
    float* toggles;

    size_t numTriSwitches;
    float* triSwitches;

    size_t numEncoders;
    float* encoders;
};

/**
 * @brief A hardware interface with no controls or audio channels.
 *
 * A host Signal uses this interface until it is given another.
 */
extern struct sig_host_HardwareInterface sig_host_emptyHardwareInterface;

/**
 * @brief Checks if an array has an element at the index.
 *
 * @param index the index
 * @param length the length of the array
 * @return bool true if the array has an element at the index
 */
bool sig_host_isInRange(float index, size_t length);

/**
 * @brief Reads a control's value.
 *
 * @param values the values of the hardware's controls
 * @param numValues the number of controls
 * @param control the index of the control
 * @return float the control's value, or 0 if there is no such control
 */
float sig_host_readControl(const float* values, size_t numValues,
    float control);

/**
 * @brief Sets a control's value.
 *
 * Does nothing if there is no such control.
 *
 * @param values the values of the hardware's controls
 * @param numValues the number of controls
 * @param control the index of the control
 * @param value the new value
 */
void sig_host_writeControl(float* values, size_t numValues, float control,
    float value);

void sig_host_registerGlobalHardwareInterface(
    struct sig_host_HardwareInterface* hardware);

struct sig_host_HardwareInterface* sig_host_getGlobalHardwareInterface();

/**
 * @brief Parameters for control inputs and outputs.
 */
struct sig_host_CV_Parameters {
    /**
     * @brief The scale applied to the value.
     */
    float scale;

    /**
     * @brief The offset added to the scaled value.
     */
    float offset;

    /**
     * @brief The index of the control in the hardware interface.
     */
    float control;
};

/**
 * @brief Reads a gate input.
 *
 * The gate is read at audio rate if the hardware supports it, otherwise
 * once per block.
 */
struct sig_host_GateIn {
    /**
     * @brief The base Signal.
     */
    struct sig_Signal signal;

    /**
     * @brief The parameters.
     */
    struct sig_host_CV_Parameters parameters;

    /**
     * @brief The outputs.
     */
    struct sig_Signal_SingleMonoOutput outputs;

    /**
     * @brief The hardware interface to read from.
     */
    struct sig_host_HardwareInterface* hardware;
};

/**
 * @brief The specification of sig_host_GateIn.
 */
extern const struct sig_spec_Signal sig_host_GateIn_spec;

/**
 * @brief Creates a new sig_host_GateIn.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_host_GateIn* sig_host_GateIn_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status);

/**
 * @brief Resets the state of a sig_host_GateIn.
 *
 * @param signal the Signal
 * @param context the signal context
 */
void sig_host_GateIn_reset(void* signal,
    struct sig_SignalContext* context);

/**
 * @brief Generates a block of output.
 *
 * @param signal the Signal
 */
void sig_host_GateIn_generate(void* signal);

/**
 * @brief Destroys a sig_host_GateIn.
 *
 * @param allocator the allocator that created the Signal
 * @param self the Signal
 */
void sig_host_GateIn_destroy(struct sig_Allocator* allocator,
    struct sig_host_GateIn* self);

/**
 * @brief The inputs of a sig_host_GateOut.
 */
struct sig_host_GateOut_Inputs {
    /**
     * @brief The value to write to the gate output.
     */
    float_array_ptr source;
};

/**
 * @brief Writes to a gate output once per block.
 *
 * The main output is the scaled and offset source.
 */
struct sig_host_GateOut {
    /**
     * @brief The base Signal.
     */
    struct sig_Signal signal;

    /**
     * @brief The parameters.
     */
    struct sig_host_CV_Parameters parameters;

    /**
     * @brief The inputs.
     */
    struct sig_host_GateOut_Inputs inputs;

    /**
     * @brief The outputs.
     */
    struct sig_Signal_SingleMonoOutput outputs;

    /**
     * @brief The hardware interface to write to.
     */
    struct sig_host_HardwareInterface* hardware;
};

/**
 * @brief The specification of sig_host_GateOut.
 */
extern const struct sig_spec_Signal sig_host_GateOut_spec;

/**
 * @brief Creates a new sig_host_GateOut.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_host_GateOut* sig_host_GateOut_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status);

/**
 * @brief Resets the state of a sig_host_GateOut.
 *
 * @param signal the Signal
 * @param context the signal context
 */
void sig_host_GateOut_reset(void* signal,
    struct sig_SignalContext* context);

/**
 * @brief Generates a block of output.
 *
 * @param signal the Signal
 */
void sig_host_GateOut_generate(void* signal);

/**
 * @brief Destroys a sig_host_GateOut.
 *
 * @param allocator the allocator that created the Signal
 * @param self the Signal
 */
void sig_host_GateOut_destroy(struct sig_Allocator* allocator,
    struct sig_host_GateOut* self);

/**
 * @brief Reads a control voltage input (including knobs).
 */
struct sig_host_CVIn {
    /**
     * @brief The base Signal.
     */
    struct sig_Signal signal;

    /**
     * @brief The parameters.
     */
    struct sig_host_CV_Parameters parameters;

    /**
     * @brief The outputs.
     */
    struct sig_Signal_SingleMonoOutput outputs;

    /**
     * @brief The hardware interface to read from.
     */
    struct sig_host_HardwareInterface* hardware;
};

/**
 * @brief The specification of sig_host_CVIn.
 */
extern const struct sig_spec_Signal sig_host_CVIn_spec;

/**
 * @brief Creates a new sig_host_CVIn.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_host_CVIn* sig_host_CVIn_new(struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status);

/**
 * @brief Resets the state of a sig_host_CVIn.
 *
 * @param signal the Signal
 * @param context the signal context
 */
void sig_host_CVIn_reset(void* signal,
    struct sig_SignalContext* context);

/**
 * @brief Generates a block of output.
 *
 * @param signal the Signal
 */
void sig_host_CVIn_generate(void* signal);

/**
 * @brief Destroys a sig_host_CVIn.
 *
 * @param allocator the allocator that created the Signal
 * @param self the Signal
 */
void sig_host_CVIn_destroy(struct sig_Allocator* allocator,
    struct sig_host_CVIn* self);

/**
 * @brief The parameters of a sig_host_FilteredCVIn.
 */
struct sig_host_FilteredCVIn_Parameters {
    /**
     * @brief The scale applied to the value.
     */
    float scale;

    /**
     * @brief The offset added to the scaled value.
     */
    float offset;

    /**
     * @brief The index of the control in the hardware interface.
     */
    float control;

    /**
     * @brief The time taken for the output to settle within 60 dB of a change.
     *
     * In seconds.
     */
    float time;
};

/**
 * @brief Reads a control voltage input and smooths it to reduce noise.
 */
struct sig_host_FilteredCVIn {
    /**
     * @brief The base Signal.
     */
    struct sig_Signal signal;

    /**
     * @brief The parameters.
     */
    struct sig_host_FilteredCVIn_Parameters parameters;

    /**
     * @brief The outputs.
     */
    struct sig_Signal_SingleMonoOutput outputs;

    /**
     * @brief The hardware interface to read from.
     */
    struct sig_host_HardwareInterface* hardware;

    /**
     * @brief The smoothing filter's coefficient.
     */
    float a1;

    /**
     * @brief The time from which the coefficient was calculated.
     */
    float previousTime;

    /**
     * @brief The smoothing filter's last output.
     */
    float previousSample;
};

/**
 * @brief The specification of sig_host_FilteredCVIn.
 */
extern const struct sig_spec_Signal sig_host_FilteredCVIn_spec;

/**
 * @brief Creates a new sig_host_FilteredCVIn.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_host_FilteredCVIn* sig_host_FilteredCVIn_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Resets the state of a sig_host_FilteredCVIn.
 *
 * @param signal the Signal
 * @param context the signal context
 */
void sig_host_FilteredCVIn_reset(void* signal,
    struct sig_SignalContext* context);

/**
 * @brief Generates a block of output.
 *
 * @param signal the Signal
 */
void sig_host_FilteredCVIn_generate(void* signal);

/**
 * @brief Destroys a sig_host_FilteredCVIn.
 *
 * @param allocator the allocator that created the Signal
 * @param self the Signal
 */
void sig_host_FilteredCVIn_destroy(struct sig_Allocator* allocator,
    struct sig_host_FilteredCVIn* self);

/**
 * @brief The parameters of a sig_host_VOctCVIn.
 */
struct sig_host_VOctCVIn_Parameters {
    /**
     * @brief The scale applied to the value.
     */
    float scale;

    /**
     * @brief The offset added to the scaled value.
     */
    float offset;

    /**
     * @brief The index of the control in the hardware interface.
     */
    float control;

    /**
     * @brief The frequency generated by a value of 0.
     *
     * The frequency is in Hz.
     */
    float middleFreq;
};

/**
 * @brief Reads a volt per octave input and converts it to a frequency.
 *
 * The scaled and offset value is in octaves.
 */
struct sig_host_VOctCVIn {
    /**
     * @brief The base Signal.
     */
    struct sig_Signal signal;

    /**
     * @brief The parameters.
     */
    struct sig_host_VOctCVIn_Parameters parameters;

    /**
     * @brief The outputs.
     */
    struct sig_Signal_SingleMonoOutput outputs;

    /**
     * @brief The hardware interface to read from.
     */
    struct sig_host_HardwareInterface* hardware;
};

/**
 * @brief The specification of sig_host_VOctCVIn.
 */
extern const struct sig_spec_Signal sig_host_VOctCVIn_spec;

/**
 * @brief Creates a new sig_host_VOctCVIn.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_host_VOctCVIn* sig_host_VOctCVIn_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Resets the state of a sig_host_VOctCVIn.
 *
 * @param signal the Signal
 * @param context the signal context
 */
void sig_host_VOctCVIn_reset(void* signal,
    struct sig_SignalContext* context);

/**
 * @brief Generates a block of output.
 *
 * @param signal the Signal
 */
void sig_host_VOctCVIn_generate(void* signal);

/**
 * @brief Destroys a sig_host_VOctCVIn.
 *
 * @param allocator the allocator that created the Signal
 * @param self the Signal
 */
void sig_host_VOctCVIn_destroy(struct sig_Allocator* allocator,
    struct sig_host_VOctCVIn* self);

/**
 * @brief The inputs of a sig_host_CVOut.
 */
struct sig_host_CVOut_Inputs {
    /**
     * @brief The value to write to the control voltage output.
     */
    float_array_ptr source;
};

// TODO: Should we have a "no output" outputs type,
// or continue with the idea of passing through the input
// for chaining?
/**
 * @brief Writes to a control voltage output once per block.
 *
 * The main output is the scaled and offset source.
 */
struct sig_host_CVOut {
    /**
     * @brief The base Signal.
     */
    struct sig_Signal signal;

    /**
     * @brief The parameters.
     */
    struct sig_host_CV_Parameters parameters;

    /**
     * @brief The inputs.
     */
    struct sig_host_CVOut_Inputs inputs;

    /**
     * @brief The outputs.
     */
    struct sig_Signal_SingleMonoOutput outputs;

    /**
     * @brief The hardware interface to write to.
     */
    struct sig_host_HardwareInterface* hardware;
};

/**
 * @brief The specification of sig_host_CVOut.
 */
extern const struct sig_spec_Signal sig_host_CVOut_spec;

/**
 * @brief Creates a new sig_host_CVOut.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_host_CVOut* sig_host_CVOut_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status);

/**
 * @brief Resets the state of a sig_host_CVOut.
 *
 * @param signal the Signal
 * @param context the signal context
 */
void sig_host_CVOut_reset(void* signal,
    struct sig_SignalContext* context);

/**
 * @brief Generates a block of output.
 *
 * @param signal the Signal
 */
void sig_host_CVOut_generate(void* signal);

/**
 * @brief Destroys a sig_host_CVOut.
 *
 * @param allocator the allocator that created the Signal
 * @param self the Signal
 */
void sig_host_CVOut_destroy(struct sig_Allocator* allocator,
    struct sig_host_CVOut* self);

/**
 * @brief Parameters for audio inputs and outputs.
 */
struct sig_host_AudioParameters {
    /**
     * @brief The index of the audio channel in the hardware interface.
     */
    float channel;

    /**
     * @brief The scale applied to each sample.
     */
    float scale;
};

/**
 * @brief The inputs of a sig_host_AudioOut.
 */
struct sig_host_AudioOut_Inputs {
    /**
     * @brief The audio to write to the channel.
     */
    float_array_ptr source;
};

/**
 * @brief Writes to an audio output channel.
 *
 * The main output is the scaled source.
 */
struct sig_host_AudioOut {
    /**
     * @brief The base Signal.
     */
    struct sig_Signal signal;

    /**
     * @brief The parameters.
     */
    struct sig_host_AudioParameters parameters;

    /**
     * @brief The inputs.
     */
    struct sig_host_AudioOut_Inputs inputs;

    /**
     * @brief The outputs.
     */
    struct sig_Signal_SingleMonoOutput outputs;

    /**
     * @brief The hardware interface to write to.
     */
    struct sig_host_HardwareInterface* hardware;
};

/**
 * @brief The specification of sig_host_AudioOut.
 */
extern const struct sig_spec_Signal sig_host_AudioOut_spec;

/**
 * @brief Creates a new sig_host_AudioOut.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_host_AudioOut* sig_host_AudioOut_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status);

/**
 * @brief Resets the state of a sig_host_AudioOut.
 *
 * @param signal the Signal
 * @param context the signal context
 */
void sig_host_AudioOut_reset(void* signal,
    struct sig_SignalContext* context);

/**
 * @brief Generates a block of output.
 *
 * @param signal the Signal
 */
void sig_host_AudioOut_generate(void* signal);

/**
 * @brief Destroys a sig_host_AudioOut.
 *
 * @param allocator the allocator that created the Signal
 * @param self the Signal
 */
void sig_host_AudioOut_destroy(struct sig_Allocator* allocator,
    struct sig_host_AudioOut* self);

/**
 * @brief Reads an audio input channel.
 */
struct sig_host_AudioIn {
    /**
     * @brief The base Signal.
     */
    struct sig_Signal signal;

    /**
     * @brief The parameters.
     */
    struct sig_host_AudioParameters parameters;

    /**
     * @brief The outputs.
     */
    struct sig_Signal_SingleMonoOutput outputs;

    /**
     * @brief The hardware interface to read from.
     */
    struct sig_host_HardwareInterface* hardware;
};

/**
 * @brief The specification of sig_host_AudioIn.
 */
extern const struct sig_spec_Signal sig_host_AudioIn_spec;

/**
 * @brief Creates a new sig_host_AudioIn.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_host_AudioIn* sig_host_AudioIn_new(
    struct sig_Allocator* allocator,
    struct sig_SignalContext* context, struct sig_Status* status);

/**
 * @brief Resets the state of a sig_host_AudioIn.
 *
 * @param signal the Signal
 * @param context the signal context
 */
void sig_host_AudioIn_reset(void* signal,
    struct sig_SignalContext* context);

/**
 * @brief Generates a block of output.
 *
 * @param signal the Signal
 */
void sig_host_AudioIn_generate(void* signal);

/**
 * @brief Destroys a sig_host_AudioIn.
 *
 * @param allocator the allocator that created the Signal
 * @param self the Signal
 */
void sig_host_AudioIn_destroy(struct sig_Allocator* allocator,
    struct sig_host_AudioIn* self);

// TODO: Replace SwitchIn and TriSwitchIn with a more generic
// implementation that operates on a configurable list of GPIO pins
// (since a three way switch just consists of two separate pins).

/**
 * @brief Reads a two-position switch or a button.
 */
struct sig_host_SwitchIn {
    /**
     * @brief The base Signal.
     */
    struct sig_Signal signal;

    /**
     * @brief The parameters.
     */
    struct sig_host_CV_Parameters parameters;

    /**
     * @brief The outputs.
     */
    struct sig_Signal_SingleMonoOutput outputs;

    /**
     * @brief The hardware interface to read from.
     */
    struct sig_host_HardwareInterface* hardware;
};

/**
 * @brief The specification of sig_host_SwitchIn.
 */
extern const struct sig_spec_Signal sig_host_SwitchIn_spec;

/**
 * @brief Creates a new sig_host_SwitchIn.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_host_SwitchIn* sig_host_SwitchIn_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Resets the state of a sig_host_SwitchIn.
 *
 * @param signal the Signal
 * @param context the signal context
 */
void sig_host_SwitchIn_reset(void* signal,
    struct sig_SignalContext* context);

/**
 * @brief Generates a block of output.
 *
 * @param signal the Signal
 */
void sig_host_SwitchIn_generate(void* signal);

/**
 * @brief Destroys a sig_host_SwitchIn.
 *
 * @param allocator the allocator that created the Signal
 * @param self the Signal
 */
void sig_host_SwitchIn_destroy(struct sig_Allocator* allocator,
    struct sig_host_SwitchIn* self);

/**
 * @brief Reads a three-position switch.
 */
struct sig_host_TriSwitchIn {
    /**
     * @brief The base Signal.
     */
    struct sig_Signal signal;

    /**
     * @brief The parameters.
     */
    struct sig_host_CV_Parameters parameters;

    /**
     * @brief The outputs.
     */
    struct sig_Signal_SingleMonoOutput outputs;

    /**
     * @brief The hardware interface to read from.
     */
    struct sig_host_HardwareInterface* hardware;
};

/**
 * @brief The specification of sig_host_TriSwitchIn.
 */
extern const struct sig_spec_Signal sig_host_TriSwitchIn_spec;

/**
 * @brief Creates a new sig_host_TriSwitchIn.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_host_TriSwitchIn* sig_host_TriSwitchIn_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Resets the state of a sig_host_TriSwitchIn.
 *
 * @param signal the Signal
 * @param context the signal context
 */
void sig_host_TriSwitchIn_reset(void* signal,
    struct sig_SignalContext* context);

/**
 * @brief Generates a block of output.
 *
 * @param signal the Signal
 */
void sig_host_TriSwitchIn_generate(void* signal);

/**
 * @brief Destroys a sig_host_TriSwitchIn.
 *
 * @param allocator the allocator that created the Signal
 * @param self the Signal
 */
void sig_host_TriSwitchIn_destroy(struct sig_Allocator* allocator,
    struct sig_host_TriSwitchIn* self);

/**
 * @brief The parameters of a sig_host_EncoderIn.
 */
struct sig_host_EncoderIn_Parameters {
    /**
     * @brief The scale applied to the value.
     */
    float scale;

    /**
     * @brief The offset added to the scaled value.
     */
    float offset;

    /**
     * @brief The index of the encoder in the hardware interface.
     */
    float turnControl;

    /**
     * @brief The index of the encoder's button in the hardware interface's
     * toggles.
     */
    float buttonControl;
};

/**
 * @brief The outputs of a sig_host_EncoderIn.
 */
struct sig_host_EncoderIn_Outputs {
    /**
     * @brief The sum of the encoder's increments, scaled and offset.
     */
    float_array_ptr main;

    /**
     * @brief The change in the encoder's position.
     *
     * The value is -1.0 if the encoder was turned counterclockwise, 1.0 if it
     * was turned clockwise, and 0.0 if it was not turned.
     */
    float_array_ptr increment;

    /**
     * @brief The gate for the encoder's button.
     *
     * The value is greater than 0.0 while the button is pressed.
     */
    float_array_ptr button;
};

/**
 * @brief Reads an encoder and its button.
 */
struct sig_host_EncoderIn {
    /**
     * @brief The base Signal.
     */
    struct sig_Signal signal;

    /**
     * @brief The parameters.
     */
    struct sig_host_EncoderIn_Parameters parameters;

    /**
     * @brief The outputs.
     */
    struct sig_host_EncoderIn_Outputs outputs;

    /**
     * @brief The hardware interface to read from.
     */
    struct sig_host_HardwareInterface* hardware;

    /**
     * @brief The sum of the encoder's increments.
     */
    float accumulator;
};

/**
 * @brief The specification of sig_host_EncoderIn.
 */
extern const struct sig_spec_Signal sig_host_EncoderIn_spec;

/**
 * @brief Creates a new sig_host_EncoderIn.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_host_EncoderIn* sig_host_EncoderIn_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Resets the state of a sig_host_EncoderIn.
 *
 * @param signal the Signal
 * @param context the signal context
 */
void sig_host_EncoderIn_reset(void* signal,
    struct sig_SignalContext* context);

/**
 * @brief Generates a block of output.
 *
 * @param signal the Signal
 */
void sig_host_EncoderIn_generate(void* signal);

/**
 * @brief Destroys a sig_host_EncoderIn.
 *
 * @param allocator the allocator that created the Signal
 * @param self the Signal
 */
void sig_host_EncoderIn_destroy(struct sig_Allocator* allocator,
    struct sig_host_EncoderIn* self);

/**
 * @brief The vocabulary for the host's Signal types.
 */
extern const struct sig_spec_Vocabulary sig_host_vocabulary;

#ifdef __cplusplus
}
#endif

#endif /* SIGNALETIC_HOST_H */
