void func_000201c8(int *node) {
    unsigned char *pool = *(unsigned char **)0x800AA710;

    *(void **)node = *(void **)(pool + 0x2C);
    *(void **)(pool + 0x2C) = node;
}
