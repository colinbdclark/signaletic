#ifndef LOOPER_H
#define LOOPER_H

#ifdef __cplusplus
extern "C" {
#endif

#include <libsignaletic.h>

struct sig_dsp_Looper_Inputs {
    float_array_ptr source;
    float_array_ptr start;
    float_array_ptr end;
    float_array_ptr speed;
    float_array_ptr record;
    float_array_ptr clear;
};

struct sig_dsp_Looper_Loop {
    struct sig_Buffer* buffer;
    size_t startIdx;
    size_t length;
    bool isEmpty;
};

struct sig_dsp_Looper {
    struct sig_Signal signal;
    struct sig_dsp_Looper_Inputs inputs;
    struct sig_Signal_SingleMonoOutput outputs;
    struct sig_dsp_Looper_Loop loop;
    size_t loopLastIdx;
    float playbackPos;
    float previousRecord;
    float previousClear;
};

/**
 * @brief The specification of sig_dsp_Looper.
 */
extern const struct sig_spec_Signal sig_dsp_Looper_spec;

/**
 * @brief Creates a new Looper.
 *
 * @param allocator the allocator to use
 * @param context the signal context
 * @param status the result. SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return the new Signal, or NULL if it could not be created
 */
struct sig_dsp_Looper* sig_dsp_Looper_new(
    struct sig_Allocator* allocator, struct sig_SignalContext* context,
    struct sig_Status* status);

/**
 * @brief Resets the state of a Looper.
 *
 * @param signal the Signal
 * @param context the signal context
 */
void sig_dsp_Looper_reset(void* signal, struct sig_SignalContext* context);

/**
 * @brief Sets the buffer to record into and play from.
 *
 * With an empty buffer, the Looper outputs its source.
 *
 * @param self the Looper
 * @param buffer the buffer
 */
void sig_dsp_Looper_setBuffer(struct sig_dsp_Looper* self,
    struct sig_Buffer* buffer);

/**
 * @brief Generates a block of output.
 *
 * @param signal the Signal
 */
void sig_dsp_Looper_generate(void* signal);

/**
 * @brief Frees a Looper.
 *
 * @param allocator the allocator used to create the Signal
 * @param self the Signal to free
 */
void sig_dsp_Looper_destroy(struct sig_Allocator* allocator,
    struct sig_dsp_Looper* self);

#ifdef __cplusplus
}
#endif

#endif /* LOOPER_H */
