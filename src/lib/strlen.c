int strlen(signed char *text) {
    signed char *cursor = text;

    if (*text != 0) {
        do {
            cursor++;
        } while (*cursor != 0);
    }
    return cursor - text;
}
