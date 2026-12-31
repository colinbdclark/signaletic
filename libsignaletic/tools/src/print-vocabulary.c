#include <stdio.h>
#include <libsignaletic-json.h>

// Sends a writer's text to standard output.
static void writeToStandardOutput(struct sig_json_Writer* writer,
    const char* text, size_t length, struct sig_Status* status) {
    (void) writer;
    size_t numWritten = fwrite(text, 1, length, stdout);
    sig_Status_reportResult(status, numWritten == length ?
        SIG_RESULT_SUCCESS : SIG_ERROR_EXCEEDS_CAPACITY);
}

int main(void) {
    struct sig_json_Writer writer;
    struct sig_Status status;
    sig_json_Writer_init(&writer, writeToStandardOutput);
    sig_Status_init(&status);

    sig_json_writeVocabulary(&writer, &sig_dsp_vocabulary, &status);
    sig_json_writeText(&writer, "\n", &status);

    return status.result == SIG_RESULT_SUCCESS && fflush(stdout) == 0 ? 0 : 1;
}
