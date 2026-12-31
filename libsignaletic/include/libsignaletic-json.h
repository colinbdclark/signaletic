#ifndef LIBSIGNALETIC_JSON_H
#define LIBSIGNALETIC_JSON_H

#include <libsignaletic.h>

#ifdef __cplusplus
extern "C" {
#endif

struct sig_json_Writer;

/**
 * @brief A function that sends text to a writer's destination.
 *
 * @param self the writer
 * @param text the text, which is not null-terminated
 * @param length the number of characters in the text
 * @param status the result. SIG_RESULT_SUCCESS if the destination received all
 * of the text. An error stops the writer.
 */
typedef void (*sig_json_writeFn)(struct sig_json_Writer* self,
    const char* text, size_t length, struct sig_Status* status);

/**
 * @brief The base type for writers, which write JSON to a destination.
 *
 * After an error, a writer stops and any function that uses it will
 * report the same error.
 */
struct sig_json_Writer {
    /**
     * @brief Sends text to the destination.
     */
    sig_json_writeFn write;

    /**
     * @brief The result of the last write.
     */
    struct sig_Status status;

    /**
     * @brief The number of objects and arrays that have begun and not ended.
     */
    size_t depth;

    /**
     * @brief Whether the current object or array has no items yet.
     */
    bool isEmpty;
};

/**
 * @brief Initialises a writer.
 *
 * @param self the writer
 * @param write the writer function
 */
void sig_json_Writer_init(struct sig_json_Writer* self,
    sig_json_writeFn write);

/**
 * @brief Checks whether an error has stopped a writer.
 *
 * @param writer the writer
 * @return bool true if the writer has reported an error
 */
bool sig_json_hasFailed(const struct sig_json_Writer* writer);

/**
 * @brief A writer that stores text in a buffer.
 */
struct sig_json_BufferWriter {
    /**
     * @brief The base writer.
     *
     * This must be the first member.
     */
    struct sig_json_Writer writer;

    /**
     * @brief The null-terminated text written so far.
     */
    char* text;

    /**
     * @brief The size of the memory for the text, in bytes.
     *
     * This includes the terminating null.
     */
    size_t capacity;

    /**
     * @brief The number of bytes written, without the terminating null.
     */
    size_t length;
};

/**
 * @brief Allocates and initialises a buffer writer.
 *
 * @param allocator the allocator to use
 * @param capacity the size of the memory for the text, in bytes
 * @param status the result. SIG_ERROR_INVALID_ARGUMENT if the capacity is 0.
 * SIG_ERROR_OUT_OF_MEMORY if an allocation fails.
 * @return struct sig_json_BufferWriter* the new buffer writer, or NULL if it
 * could not be created
 */
struct sig_json_BufferWriter* sig_json_BufferWriter_new(
    struct sig_Allocator* allocator, size_t capacity,
    struct sig_Status* status);

/**
 * @brief Initialises a buffer writer with no text.
 *
 * @param self the buffer writer
 * @param text the memory for the text
 * @param capacity the size of the memory in bytes, which must be at least 1
 */
void sig_json_BufferWriter_init(struct sig_json_BufferWriter* self,
    char* text, size_t capacity);

/**
 * @brief Appends text to a buffer writer's memory.
 *
 * This is a buffer writer's sig_json_writeFn. If there is not enough room for
 * all of the text, none of it is written.
 *
 * @param self the buffer writer's writer member
 * @param text the text
 * @param length the number of characters in the text
 * @param status the result. SIG_ERROR_EXCEEDS_CAPACITY if there is not enough
 * room for the text.
 */
void sig_json_BufferWriter_write(struct sig_json_Writer* self,
    const char* text, size_t length, struct sig_Status* status);

/**
 * @brief Destroys a buffer writer created by sig_json_BufferWriter_new.
 *
 * @param allocator the allocator to use
 * @param self the buffer writer
 */
void sig_json_BufferWriter_destroy(struct sig_Allocator* allocator,
    struct sig_json_BufferWriter* self);

/**
 * @brief Writes text without changing it.
 *
 * @param writer the writer
 * @param text the text
 * @param status the result. The first error that the writer reported, if any.
 */
void sig_json_writeText(struct sig_json_Writer* writer, const char* text,
    struct sig_Status* status);

/**
 * @brief Writes a string value.
 *
 * @param writer the writer
 * @param string the string, in UTF-8
 * @param status the result. The first error that the writer reported, if any.
 */
void sig_json_writeString(struct sig_json_Writer* writer, const char* string,
    struct sig_Status* status);

/**
 * @brief Writes one character of a string value, escaping it if necessary.
 *
 * @param writer the writer
 * @param character the character, or one byte of a longer UTF-8 character
 * @param status the result. The first error that the writer reported, if any.
 */
void sig_json_writeCharacter(struct sig_json_Writer* writer, char character,
    struct sig_Status* status);

/**
 * @brief Writes a number with the fewest digits that convert back to the same
 * float.
 *
 * @param writer the writer
 * @param value the number
 * @param status the result. SIG_ERROR_INVALID_ARGUMENT if the number is
 * infinite or not a number, which JSON cannot represent. Otherwise, the first
 * error that the writer reported, if any.
 */
void sig_json_writeFloat(struct sig_json_Writer* writer, float value,
    struct sig_Status* status);

/**
 * @brief Starts a new line, indented by four spaces for each level of depth.
 *
 * @param writer the writer
 * @param status the result. The first error that the writer reported, if any.
 */
void sig_json_writeNewLine(struct sig_json_Writer* writer,
    struct sig_Status* status);

/**
 * @brief Begins an object.
 *
 * @param writer the writer
 * @param status the result. The first error that the writer reported, if any.
 */
void sig_json_beginObject(struct sig_json_Writer* writer,
    struct sig_Status* status);

/**
 * @brief Ends the current object.
 *
 * @param writer the writer
 * @param status the result. SIG_ERROR_INVALID_ARGUMENT if nothing has begun.
 * Otherwise, the first error that the writer reported, if any.
 */
void sig_json_endObject(struct sig_json_Writer* writer,
    struct sig_Status* status);

/**
 * @brief Begins an array.
 *
 * @param writer the writer
 * @param status the result. The first error that the writer reported, if any.
 */
void sig_json_beginArray(struct sig_json_Writer* writer,
    struct sig_Status* status);

/**
 * @brief Ends the current array.
 *
 * @param writer the writer
 * @param status the result. SIG_ERROR_INVALID_ARGUMENT if nothing has begun.
 * Otherwise, the first error that the writer reported, if any.
 */
void sig_json_endArray(struct sig_json_Writer* writer,
    struct sig_Status* status);

/**
 * @brief Begins an item of the current array on a new line.
 *
 * The next value written is the item's value.
 *
 * @param writer the writer
 * @param status the result. The first error that the writer reported, if any.
 */
void sig_json_beginItem(struct sig_json_Writer* writer,
    struct sig_Status* status);

/**
 * @brief Begins a member of the current object on a new line.
 *
 * The next value written is the member's value.
 *
 * @param writer the writer
 * @param name the member's name
 * @param status the result. The first error that the writer reported, if any.
 */
void sig_json_beginMember(struct sig_json_Writer* writer, const char* name,
    struct sig_Status* status);

/**
 * @brief Writes the name, rate, and default value of an input or a parameter.
 *
 * @param writer the writer
 * @param port the specification of the input or parameter
 * @param status the result. SIG_ERROR_INVALID_ARGUMENT if the default value is
 * infinite or not a number. Otherwise, the first error that the writer
 * reported, if any.
 */
void sig_json_writeInput(struct sig_json_Writer* writer,
    const struct sig_spec_Port* port, struct sig_Status* status);

/**
 * @brief Writes the name and rate of an output.
 *
 * @param writer the writer
 * @param port the specification of the output
 * @param status the result. The first error that the writer reported, if any.
 */
void sig_json_writeOutput(struct sig_json_Writer* writer,
    const struct sig_spec_Port* port, struct sig_Status* status);

/**
 * @brief Writes a Signal type's name, inputs, parameters, and outputs as an
 * object.
 *
 * The inputs member contains the parameters too.
 *
 * @param writer the writer
 * @param spec the specification of the Signal's type
 * @param status the result. SIG_ERROR_INVALID_ARGUMENT if a default value is
 * infinite or not a number. Otherwise, the first error that the writer
 * reported, if any.
 */
void sig_json_writeSignal(struct sig_json_Writer* writer,
    const struct sig_spec_Signal* spec, struct sig_Status* status);

/**
 * @brief Writes a vocabulary as an object.
 *
 * The object's types member contains a member for each Signal type, named after
 * the type. Its spec member is the C name of the type's specification.
 *
 * @param writer the writer
 * @param vocabulary the vocabulary
 * @param status the result. SIG_ERROR_INVALID_ARGUMENT if a default value is
 * infinite or not a number. Otherwise, the first error that the writer
 * reported, if any.
 */
void sig_json_writeVocabulary(struct sig_json_Writer* writer,
    const struct sig_spec_Vocabulary* vocabulary, struct sig_Status* status);

#ifdef __cplusplus
}
#endif

#endif // LIBSIGNALETIC_JSON_H
