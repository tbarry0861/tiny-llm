#include <stdio.h>
#include <stdlib.h>

#include "cJSON.h"

int main(void)
{
    const char *path = "model/tokenizer/vocab.json";

    FILE *file = fopen(path, "rb");
    if (!file) {
        perror(path);
        return 1;
    }

    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    rewind(file);

    if (size < 0) {
        fclose(file);
        return 1;
    }

    char *buffer = malloc((size_t)size + 1);
    if (!buffer) {
        fclose(file);
        return 1;
    }

    size_t read_count = fread(buffer, 1, (size_t)size, file);
    fclose(file);

    buffer[read_count] = '\0';

    cJSON *root = cJSON_Parse(buffer);
    free(buffer);

    if (!root) {
        puts("JSON PARSE FAILED");
        return 1;
    }

    if (!cJSON_IsObject(root)) {
        puts("EXPECTED JSON OBJECT");
        cJSON_Delete(root);
        return 1;
    }

    printf("Vocabulary entries: %d\n",
           cJSON_GetArraySize(root));

    cJSON_Delete(root);

    puts("CJSON PASS");
    return 0;
}