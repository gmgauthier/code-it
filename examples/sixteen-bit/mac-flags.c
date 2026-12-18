/* Macintosh 128/512. A flag may sit in the high byte of a pointer. */
char *p;

void mark(void)
{
    p = p | 0x80000000;
}
