// Stub UART for host tests: the sim display writes frames here; the tests do not read them.
void uart_putc(char c) { (void)c; }
void uart_puts(const char *s) { (void)s; }
void uart_print_uint(unsigned int v) { (void)v; }
void uart_print_hex(unsigned int v) { (void)v; }
