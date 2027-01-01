#pragma once

#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

int handlebarBoardIsFd(int fd);
ssize_t handlebarBoardRead(int fd, void *buf, size_t count);
ssize_t handlebarBoardWrite(int fd, const void *buf, size_t count);
