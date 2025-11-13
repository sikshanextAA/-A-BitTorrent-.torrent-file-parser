#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// Global pointer to our data buffer
unsigned char *data_ptr;

// Forward declaration for the main parsing function
void parse_bencode(int depth);

void print_indent(int depth) {
    for (int i = 0; i < depth; i++) printf("  ");
}

void parse_string(int depth) {
    long long len = strtoll((const char*)data_ptr, (char**)&data_ptr, 10);
    if (*data_ptr == ':') {
        data_ptr++;
        print_indent(depth);
        printf("String (len %lld): \"%.*s\"\n", len, (int)len, data_ptr);
        data_ptr += len;
    }
}

void parse_integer(int depth) {
    data_ptr++; // Skip 'i'
    long long val = strtoll((const char*)data_ptr, (char**)&data_ptr, 10);
    if (*data_ptr == 'e') {
        data_ptr++; // Skip 'e'
        print_indent(depth);
        printf("Integer: %lld\n", val);
    }
}

void parse_list(int depth) {
    data_ptr++; // Skip 'l'
    print_indent(depth);
    printf("List [\n");
    while (*data_ptr != 'e') {
        parse_bencode(depth + 1);
    }
    data_ptr++; // Skip 'e'
    print_indent(depth);
    printf("]\n");
}

void parse_dictionary(int depth) {
    data_ptr++; // Skip 'd'
    print_indent(depth);
    printf("Dictionary {\n");
    while (*data_ptr != 'e') {
        // Parse key (must be a string)
        parse_string(depth + 1);
        // Parse value
        parse_bencode(depth + 1);
    }
    data_ptr++; // Skip 'e'
    print_indent(depth);
    printf("}\n");
}

void parse_bencode(int depth) {
    if (isdigit(*data_ptr)) {
        parse_string(depth);
    } else if (*data_ptr == 'i') {
        parse_integer(depth);
    } else if (*data_ptr == 'l') {
        parse_list(depth);
    } else if (*data_ptr == 'd') {
        parse_dictionary(depth);
    } else {
        // Should not happen in valid bencode
        data_ptr++;
    }
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <filename.torrent>\n", argv[0]);
        return 1;
    }

    FILE *file = fopen(argv[1], "rb");
    if (!file) {
        perror("Error opening file");
        return 1;
    }

    fseek(file, 0, SEEK_END);
    long fsize = ftell(file);
    fseek(file, 0, SEEK_SET);

    unsigned char *buffer = malloc(fsize);
    if (!buffer) {
        fprintf(stderr, "Memory allocation failed.\n");
        return 1;
    }
    
    fread(buffer, 1, fsize, file);
    fclose(file);

    data_ptr = buffer;
    
    printf("--- Parsing .torrent file: %s ---\n", argv[1]);
    parse_bencode(0);
    printf("\n--- End of file ---\n");

    free(buffer);
    return 0;
}