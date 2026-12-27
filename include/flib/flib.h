#ifndef FLIB_H
#define FLIB_H

#include "ffile.h"
#include "fio.h"
#include "fmemory.h"

#ifndef F_BUFSIZE
#define F_BUFSIZE 4096
#endif

#ifndef WORD
#define WORD sizeof(size_t)
#endif

#ifndef F_RDONLY
#define F_RDONLY (1 << 0)
#endif

#ifndef F_WRONLY
#define F_WRONLY (1 << 1)
#endif

#ifndef F_RDWR
#define F_RDWR (F_RDONLY | F_WRONLY)
#endif

#endif
