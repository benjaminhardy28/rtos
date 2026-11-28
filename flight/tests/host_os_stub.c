/* Host stand-in for the kernel mutex so the real app/ mailbox modules
 * compile into single-threaded host tests unchanged. Coherency is the
 * kernel's job on target; these tests validate the PROTOCOL. */
#include "../../include/os/mutex.h"

int os_mutex_init(os_mutex_t *mutex){(void)mutex;return 0;}
int os_mutex_lock(os_mutex_t *mutex){(void)mutex;return 0;}
int os_mutex_unlock(os_mutex_t *mutex){(void)mutex;return 0;}
