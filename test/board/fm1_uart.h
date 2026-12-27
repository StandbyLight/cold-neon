/* the MIDI jack: what jack_says() puts on the wire arrives in the ring as the DMA would put it there */
static volatile uint8_t *um_r; static uint32_t um_n, um_w, um_new;
static void fm1_uart1_midi_init(volatile uint8_t *ring, uint32_t len) { um_r = ring; um_n = len; }
static uint32_t fm1_uart1_rx_take(void) { uint32_t n = um_new; um_new = 0; return n; }
static void jack_says(const char *b, uint32_t n) { while (n--) { um_r[um_w++ % um_n] = (uint8_t)*b++; um_new++; } }
