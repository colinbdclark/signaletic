#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libsignaletic-json.h>

void sig_json_Writer_init(struct sig_json_Writer* self,
    sig_json_writeFn write) {
    self->write = write;
    self->depth = 0;
    self->isEmpty = true;
    sig_Status_init(&self->status);
}

struct sig_json_BufferWriter* sig_json_BufferWriter_new(
    struct sig_Allocator* allocator, size_t capacity,
    struct sig_Status* status) {
    if (capacity == 0) {
        sig_Status_reportResult(status, SIG_ERROR_INVALID_ARGUMENT);
        return NULL;
    }

    struct sig_json_BufferWriter* self = sig_MALLOC(allocator,
        struct sig_json_BufferWriter);
    if (self == NULL) {
        sig_Status_reportResult(status, SIG_ERROR_OUT_OF_MEMORY);
        return NULL;
    }

    char* text = allocator->impl->malloc(allocator, capacity);
    if (text == NULL) {
        allocator->impl->free(allocator, self);
        sig_Status_reportResult(status, SIG_ERROR_OUT_OF_MEMORY);
        return NULL;
    }

    sig_json_BufferWriter_init(self, text, capacity);
    sig_Status_reportResult(status, SIG_RESULT_SUCCESS);

    return self;
}

void sig_json_BufferWriter_init(struct sig_json_BufferWriter* self,
    char* text, size_t capacity) {
    sig_json_Writer_init(&self->writer, sig_json_BufferWriter_write);
    self->text = text;
    self->capacity = capacity;
    self->length = 0;
    self->text[0] = '\0';
}

void sig_json_BufferWriter_write(struct sig_json_Writer* self,
    const char* text, size_t length, struct sig_Status* status) {
    struct sig_json_BufferWriter* buffer =
        (struct sig_json_BufferWriter*) self;

    if (length >= buffer->capacity - buffer->length) {
        sig_Status_reportResult(status, SIG_ERROR_EXCEEDS_CAPACITY);
        return;
    }

    memcpy(&buffer->text[buffer->length], text, length);
    buffer->length += length;
    buffer->text[buffer->length] = '\0';
    sig_Status_reportResult(status, SIG_RESULT_SUCCESS);
}

void sig_json_writeText(struct sig_json_Writer* writer, const char* text,
    struct sig_Status* status) {
    if (!sig_json_hasFailed(writer)) {
        writer->write(writer, text, strlen(text), &writer->status);
    }

    sig_Status_reportResult(status, writer->status.result);
}

void sig_json_BufferWriter_destroy(struct sig_Allocator* allocator,
    struct sig_json_BufferWriter* self) {
    allocator->impl->free(allocator, self->text);
    allocator->impl->free(allocator, self);
}

bool sig_json_hasFailed(const struct sig_json_Writer* writer) {
    return writer->status.result != SIG_RESULT_NONE &&
        writer->status.result != SIG_RESULT_SUCCESS;
}

// Stops a writer with an error unless an earlier error has already stopped it.
static void sig_json_fail(struct sig_json_Writer* writer,
    enum sig_Result error, struct sig_Status* status) {
    if (!sig_json_hasFailed(writer)) {
        sig_Status_reportResult(&writer->status, error);
    }

    sig_Status_reportResult(status, writer->status.result);
}

void sig_json_writeString(struct sig_json_Writer* writer, const char* string,
    struct sig_Status* status) {
    sig_json_writeText(writer, "\"", status);
    for (size_t i = 0; string[i] != '\0'; i++) {
        sig_json_writeCharacter(writer, string[i], status);
    }
    sig_json_writeText(writer, "\"", status);
}

void sig_json_writeCharacter(struct sig_json_Writer* writer, char character,
    struct sig_Status* status) {
    char escaped[8];

    if ((unsigned char) character < 0x20) {
        snprintf(escaped, sizeof(escaped), "\\u%04x", character);
    } else if (character == '"' || character == '\\') {
        snprintf(escaped, sizeof(escaped), "\\%c", character);
    } else {
        snprintf(escaped, sizeof(escaped), "%c", character);
    }

    sig_json_writeText(writer, escaped, status);
}

void sig_json_writeFloat(struct sig_json_Writer* writer, float value,
    struct sig_Status* status) {
    char digits[32];

    if (!isfinite(value)) {
        sig_json_fail(writer, SIG_ERROR_INVALID_ARGUMENT, status);
        return;
    }

    // Nine significant digits are enough for any float.
    for (int precision = 6; precision <= 9; precision++) {
        snprintf(digits, sizeof(digits), "%.*g", precision, (double) value);
        if (strtof(digits, NULL) == value) {
            break;
        }
    }

    sig_json_writeText(writer, digits, status);
}

void sig_json_writeNewLine(struct sig_json_Writer* writer,
    struct sig_Status* status) {
    sig_json_writeText(writer, "\n", status);
    for (size_t i = 0; i < writer->depth; i++) {
        sig_json_writeText(writer, "    ", status);
    }
}

static void sig_json_begin(struct sig_json_Writer* writer, const char* bracket,
    struct sig_Status* status) {
    sig_json_writeText(writer, bracket, status);
    writer->depth++;
    writer->isEmpty = true;
}

// Ends an object or an array.
static void sig_json_end(struct sig_json_Writer* writer, const char* bracket,
    struct sig_Status* status) {
    if (writer->depth == 0) {
        sig_json_fail(writer, SIG_ERROR_INVALID_ARGUMENT, status);
        return;
    }

    writer->depth--;
    if (!writer->isEmpty) {
        sig_json_writeNewLine(writer, status);
    }

    sig_json_writeText(writer, bracket, status);
    writer->isEmpty = false;
}

void sig_json_beginObject(struct sig_json_Writer* writer,
    struct sig_Status* status) {
    sig_json_begin(writer, "{", status);
}

void sig_json_endObject(struct sig_json_Writer* writer,
    struct sig_Status* status) {
    sig_json_end(writer, "}", status);
}

void sig_json_beginArray(struct sig_json_Writer* writer,
    struct sig_Status* status) {
    sig_json_begin(writer, "[", status);
}

void sig_json_endArray(struct sig_json_Writer* writer,
    struct sig_Status* status) {
    sig_json_end(writer, "]", status);
}

void sig_json_beginItem(struct sig_json_Writer* writer,
    struct sig_Status* status) {
    if (!writer->isEmpty) {
        sig_json_writeText(writer, ",", status);
    }

    sig_json_writeNewLine(writer, status);
    writer->isEmpty = false;
}

void sig_json_beginMember(struct sig_json_Writer* writer, const char* name,
    struct sig_Status* status) {
    sig_json_beginItem(writer, status);
    sig_json_writeString(writer, name, status);
    sig_json_writeText(writer, ": ", status);
}

// Writes the members that inputs, parameters, and outputs have in common.
static void sig_json_writePortMembers(struct sig_json_Writer* writer,
    const struct sig_spec_Port* port, struct sig_Status* status) {
    sig_json_writeText(writer, "\"name\": ", status);
    sig_json_writeString(writer, port->name, status);
    sig_json_writeText(writer, ", \"rate\": ", status);
    sig_json_writeString(writer,
        port->rate == SIG_SPEC_PORT_RATE_CONTROL ? "control" : "audio",
        status);
}

void sig_json_writeInput(struct sig_json_Writer* writer,
    const struct sig_spec_Port* port, struct sig_Status* status) {
    sig_json_writeText(writer, "{ ", status);
    sig_json_writePortMembers(writer, port, status);
    sig_json_writeText(writer, ", \"default\": ", status);
    sig_json_writeFloat(writer, port->defaultValue, status);
    sig_json_writeText(writer, " }", status);
}

void sig_json_writeOutput(struct sig_json_Writer* writer,
    const struct sig_spec_Port* port, struct sig_Status* status) {
    sig_json_writeText(writer, "{ ", status);
    sig_json_writePortMembers(writer, port, status);
    sig_json_writeText(writer, " }", status);
}

// Writes the inputs and outputs members of the current object.
static void sig_json_writePorts(struct sig_json_Writer* writer,
    const struct sig_spec_Signal* spec, struct sig_Status* status) {
    sig_json_beginMember(writer, "inputs", status);
    sig_json_beginArray(writer, status);
    for (size_t i = 0; i < spec->numInputs; i++) {
        sig_json_beginItem(writer, status);
        sig_json_writeInput(writer, &spec->inputs[i], status);
    }
    sig_json_endArray(writer, status);

    sig_json_beginMember(writer, "outputs", status);
    sig_json_beginArray(writer, status);
    for (size_t i = 0; i < spec->numOutputs; i++) {
        sig_json_beginItem(writer, status);
        sig_json_writeOutput(writer, &spec->outputs[i], status);
    }
    sig_json_endArray(writer, status);
}

void sig_json_writeSignal(struct sig_json_Writer* writer,
    const struct sig_spec_Signal* spec, struct sig_Status* status) {
    sig_json_beginObject(writer, status);
    sig_json_beginMember(writer, "name", status);
    sig_json_writeString(writer, spec->name, status);
    sig_json_writePorts(writer, spec, status);
    sig_json_endObject(writer, status);
}

void sig_json_writeVocabulary(struct sig_json_Writer* writer,
    const struct sig_spec_Vocabulary* vocabulary,
    struct sig_Status* status) {
    sig_json_beginObject(writer, status);
    sig_json_beginMember(writer, "types", status);
    sig_json_beginObject(writer, status);
    for (size_t i = 0; i < vocabulary->numEntries; i++) {
        const struct sig_spec_VocabularyEntry* entry = &vocabulary->entries[i];
        sig_json_beginMember(writer, entry->spec->name, status);
        sig_json_beginObject(writer, status);
        sig_json_beginMember(writer, "spec", status);
        sig_json_writeString(writer, entry->symbol, status);
        sig_json_writePorts(writer, entry->spec, status);
        sig_json_endObject(writer, status);
    }
    sig_json_endObject(writer, status);
    sig_json_endObject(writer, status);
}
