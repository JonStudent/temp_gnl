*This project has been created as part of the 42 curriculum by joabasil.*

# get_next_line

> Read a file descriptor one line at a time, without ever loading the whole file in memory.

## Description

**get_next_line** is a C function that returns the next line of text available on a file descriptor each time it is called:

```c
char	*get_next_line(int fd);
```

The goal of the project is to learn about **static variables**, **file descriptors**, **buffered I/O** and **manual memory management** in C, using only `read`, `malloc` and `free`.

**Behaviour in short**

- Each call returns the next line, **including the trailing `\n`** when there is one.
- The last line of a file is returned without `\n` if the file does not end with one.
- It returns `NULL` when there is nothing left to read, or when an error occurs (invalid fd, `read` failure, allocation failure).
- The returned string is allocated with `malloc` and must be freed by the caller.
- The size of the internal read buffer is set at compile time with `-D BUFFER_SIZE=n`.
- Works on regular files as well as standard input.

**Bonus part**

The bonus version keeps one independent reading state per file descriptor, so you can alternate calls between several open files without losing your place in any of them. It also uses a single static variable.

### Project files

| File | Role |
|------|------|
| `get_next_line.c` | `get_next_line()`: entry point and line buffer allocation |
| `get_next_line_utils.c` | `utils()`: reads, copies and decides when to stop |
| `get_next_line.h` | Prototypes, `BUFFER_SIZE` and the state structure |
| `get_next_line_bonus.c` | Same as above, multi-fd version |
| `get_next_line_utils_bonus.c` | Same as above, multi-fd version |
| `get_next_line_bonus.h` | Header of the bonus version |

## Instructions

### Compilation

The function is not a standalone program: compile it together with your own `main`.

```bash
# Mandatory part
cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 \
   get_next_line.c get_next_line_utils.c main.c -o gnl

# Bonus part
cc -Wall -Wextra -Werror -D BUFFER_SIZE=42 \
   get_next_line_bonus.c get_next_line_utils_bonus.c main.c -o gnl_bonus
```

`BUFFER_SIZE` can be any positive value (`1`, `42`, `9999`, `10000000`…). The function must behave identically for all of them.

### Usage

```c
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include "get_next_line.h"

int	main(int argc, char **argv)
{
	int		fd;
	char	*line;

	if (argc != 2)
		return (1);
	fd = open(argv[1], O_RDONLY);
	if (fd < 0)
		return (1);
	line = get_next_line(fd);
	while (line)
	{
		printf("%s", line);
		free(line);
		line = get_next_line(fd);
	}
	close(fd);
	return (0);
}
```

Reading from standard input also works:

```bash
./gnl /dev/stdin < some_file.txt
```

**Bonus: several files at once**

```c
int		fd1 = open("a.txt", O_RDONLY);
int		fd2 = open("b.txt", O_RDONLY);
char	*l1 = get_next_line(fd1);   // 1st line of a.txt
char	*l2 = get_next_line(fd2);   // 1st line of b.txt
char	*l3 = get_next_line(fd1);   // 2nd line of a.txt, nothing was lost
```

### Testing and checking for leaks

```bash
# Try several buffer sizes
for n in 1 2 5 42 1024 10000000; do
	cc -Wall -Wextra -Werror -D BUFFER_SIZE=$n \
	   get_next_line.c get_next_line_utils.c main.c -o gnl && ./gnl file.txt
done

# Memory errors and leaks
valgrind --leak-check=full --show-leak-kinds=all ./gnl file.txt
```

Cases worth testing: empty file, file with only `\n`, file without trailing newline, very long lines, a line exactly `BUFFER_SIZE` long, invalid fd (`-1`, `1024`), a closed fd, and (bonus) interleaved reads on several fds.

### Limitations

- Only the file descriptors `0` to `OPEN_MAX - 1` are supported (`OPEN_MAX` comes from `<stdio.h>` and is platform dependent, e.g. 16 with glibc). Anything outside this range makes the function return `NULL`.
- The function never closes a file descriptor: this is the caller's job.

## Algorithm

### Overview

The function never reads a whole file and never searches for `'\n'` in a big string. Instead it works as a **byte-by-byte pipeline between two buffers**:

```
          read()                          copy 1 byte at a time
  fd  ───────────►  read buffer  ──────────────────────────────►  line buffer  ───►  returned to caller
                    (BUFFER_SIZE,                                 (heap, grows by
                     static, kept                                  BUFFER_SIZE steps)
                     between calls)
```

The read buffer lives in a **static** structure, so whatever was read but not yet consumed (the part *after* the `\n`) is still there at the next call. That is the entire "memory" of the function between two calls.

### The state structure

Each file descriptor owns one state structure (`t_fd`). In the mandatory part there is a single static instance; in the bonus part there is a static **array of `OPEN_MAX` instances, indexed directly by the file descriptor**.

| Field | Meaning |
|-------|---------|
| `read_buffer` | Read buffer of `BUFFER_SIZE` bytes, filled by `read` |
| `red` | Number of bytes of `read_buffer` not yet consumed (or a negative value after a `read` error) |
| `read_i` | Position of the next byte to consume in `read_buffer` |
| `rtn_buffer` | Line buffer: the line currently being built |
| `rtn_i` | Number of bytes already stored in `rtn_buffer` |
| `temp_buffer`, `tmp_i` | Temporary buffer and its index, used only when the line buffer grows |
| `f` | One-shot flag used when the line buffer grows (see step 5) |
| `eof` | Set to 1 when a short read shows the end of the file was reached |

### Step by step

**1. Validation (`get_next_line`)**
The call is rejected (returns `NULL`) if `fd` is eof of `[0, OPEN_MAX)` or if `read(fd, 0, 0) == -1`. This zero-byte `read` is a free way to detect a bad or unreadable descriptor without consuming any data. On a read error the pending bytes of that fd are discarded (`red = 0`), so a stale state cannot leak into a later call.

**2. Allocating the line buffer (`get_next_line`)**
A temporary buffer of `rtn_i + BUFFER_SIZE + 1` bytes is allocated (the `+ 1` is for the final `'\0'`). The `rtn_i` bytes already collected are copied into it, the old line buffer is freed if the function owns it, and the temporary buffer becomes the new line buffer. At the beginning of a line `rtn_i` is 0, so this simply allocates `BUFFER_SIZE + 1` bytes.

**3. Refilling the read buffer (`utils`)**
If no unread bytes remain (`red == 0`), one `read(fd, read_buffer, BUFFER_SIZE)` is performed and `read_i` is reset. If it returns fewer than `BUFFER_SIZE` bytes, the end of the file has been reached and `eof` is set.

**4. Error and end-of-file handling (`utils`)**
The function frees the line buffer and returns `NULL` if the allocation failed, if `read` failed, or if the file is exhausted while the line buffer is still empty. This is what makes the *last* call return `NULL` without leaking anything.

**5. Growing the line buffer**
Whenever `rtn_i` is a non-zero multiple of `BUFFER_SIZE`, the line buffer is full, so `utils` re-enters `get_next_line`, which performs step 2 again with `rtn_i + BUFFER_SIZE + 1` bytes (copy, free the old buffer, keep the new one). The flag `f` makes this work correctly:

- `f` is `0` at the beginning of every line, so the buffer that was handed to the caller by the previous call is **never freed** by the next call.
- It is raised to `1` right before re-entering `get_next_line`, which tells it that the current line buffer belongs to the function and has to be freed.
- Right after the re-entry, `rtn_i` is still a multiple of `BUFFER_SIZE`; the same test lowers `f` back to `0` and skips the growth, so the buffer is not enlarged twice for the same boundary.

**6. Copying one byte (`utils`)**
One byte moves from `rd_buf` to the line buffer: `red` decreases, `read_i` and `rtn_i` increase.

**7. Stopping condition (`utils`)**
If the byte just copied is not `'\n'` and there is still something to read (unread bytes remain, or the end of the file has not been reached), `utils` calls itself to process the next byte. Otherwise the line buffer is terminated with `'\0'`, `rtn_i` is reset to 0 and the line is returned. The unread bytes left in `read_buffer` are preserved for the next call.

### Why this algorithm?

- **Only what the subject allows.** It needs nothing but `read`, `malloc` and `free`: no `strchr`, `strjoin`, `strdup`… and therefore no helper library to write or to debug. The whole logic fits in two functions.
- **No global variable.** All the persistent data lives in a `static` structure local to `get_next_line`, which is exactly what the subject asks for.
- **Independent of `BUFFER_SIZE`.** Because bytes are consumed one at a time and the line buffer grows in `BUFFER_SIZE` steps, the algorithm gives the same result for a buffer of 1 byte or 10 million bytes, for lines shorter or much longer than the buffer, and when a line boundary falls exactly on a buffer boundary.
- **Memory is easy to reason about.** At any time there is at most one line buffer per call (plus a temporary one during growth). Each buffer has a single owner, either the function or the caller, and the `f` flag encodes that ownership, which keeps the function free of leaks and double frees.
- **Bytes are read only once.** Nothing is read ahead beyond one `BUFFER_SIZE` block per fd, and no byte is read twice, so reading a file line by line stays proportional to its size.
- **Bonus: constant-time fd lookup.** Using a static array indexed by the file descriptor avoids dynamic per-fd structures (no linked list to search, create or clean up) and makes it impossible for one fd's data to be mixed up with another's.

## Resources

### References

- [`read(2)` – Linux manual page](https://man7.org/linux/man-pages/man2/read.2.html)
- [`malloc(3)` / `free(3)` – Linux manual page](https://man7.org/linux/man-pages/man3/malloc.3.html)
- [The GNU C Library Reference Manual](https://www.gnu.org/software/libc/manual/) (low-level I/O and file descriptors)
- [Valgrind Quick Start Guide](https://valgrind.org/docs/manual/quick-start.html) (leak and memory error detection)

### Use of AI

- **README.md**: AI (Claude, by Anthropic) was used to draft and structure this document from the source code: section layout, wording of the algorithm explanation, and usage examples. The content was then reviewed against the code.
