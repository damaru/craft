/* Test harness: a foreign function that receives a SafeC null pointer. */
int is_null(void *p)
{
    return p == 0;
}
