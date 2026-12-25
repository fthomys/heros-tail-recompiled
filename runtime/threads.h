#ifndef HEROS_TAIL_THREADS_H
#define HEROS_TAIL_THREADS_H

/* Every `seconds`, with guest function names. The toolkit's watchdog only sees the main thread. */
void threads_dump_every(int seconds);

#endif
