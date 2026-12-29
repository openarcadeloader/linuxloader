#include <stdio.h>

// Hummer's motion control board, on the second serial port.
int motionboardIsFd(int fd);
ssize_t motionboardRead(int fd, void *buf, size_t count);
ssize_t motionboardWrite(int fd, const void *buf, size_t count);
