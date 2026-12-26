/* Only used on macOS, and only for speed: runs Watcom's wcc386.exe under Rosetta 2, some 30 times faster than the CPU emulator.
 * wccemu.py builds this file with clang (x86_64) and starts it; where that isn't possible, wccemu.py's own emulator does the work.
 *
 * A 64-bit process may run 32-bit code through a segment descriptor of its own (Wine does the same). The program and its DLL are
 * copied to their usual addresses, and the KERNEL32 functions they import are written out below: the same ones as in wccemu.py, with
 * the same results at the same addresses. The heap above all: Watcom's code depends on where its blocks are (`imul` or shifts, CLAUDE.md).
 * So a change here belongs into wccemu.py too, and the other way round; `python tools/wccemu.py --check` compares the two.
 *
 * Where this program gives up (an exit code of 120 or 121), wccemu.py repeats the run in the emulator. One known case: Rosetta doesn't
 * have the instruction `verr` in Watcom's longjmp(), which wcc386 calls after a fatal error such as a missing source file.
 *
 * It serves requests until stdin closes: every request is one run of the compiler, from memory put back to its first state. Numbers
 * are 32-bit, strings have their length in front.
 *   once:     repository, stub count, {argument count, length of the code or 0, code} for each stub, then the images:
 *             {Windows path, base, entry, size, bytes, sections {address, size, flags}, imports {address, stub}, exports {name, address}}
 *   request:  command line, program, current directory, environment block
 *   reply:    exit code, output
 */
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <fnmatch.h>
#include <setjmp.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <architecture/i386/table.h>
#include <i386/user_ldt.h>

typedef uint32_t u32;
#define P(a) ((void *)(uintptr_t)(a))
#define AT(a) (*(u32 *)P(a))
enum
{
	STACK = 0x00100000, STACK_SIZE = 0x00100000, STUBS = 0x7ff00000, SYSTEM = 0x7ff10000,
	TLS = SYSTEM + 0x1000, LAST_ERROR = SYSTEM + 0x1200, TEXT = SYSTEM + 0x2000, GATE = STUBS + 0xf000,
	HEAP = 0x01000000, HEAP_END = 0x60000000, HEAP_CHUNK = 0x02000000
};
enum { FILE_NOT_FOUND = 2, INVALID_HANDLE = 6, NO_MORE_FILES = 18, MODULE_NOT_FOUND = 126, PROC_NOT_FOUND = 127 };
#define FILETIME_1970 116444736000000000ull

/* Keeps everything below 2 GB free for the program (linked at 0x1000, see wccemu.py). */
__asm__(".zerofill LOW,LOW,_low,0x7ffff000,12");

/* ---- between 64 and 32 bits ---- */
u32 g_eax, g_ecx, g_edx, g_ebx, g_esi, g_edi, g_ebp, g_esp;
struct { u32 eip; unsigned short cs; } __attribute__((packed)) g_far;
unsigned short g_fs, g_ds = 0x23;
uint64_t g_host_rsp;
void run32(void), enter64(void), call_api(void);

__asm__(
	".text\n.globl _run32\n_run32:\n"
	"	pushq %rbx\n	pushq %rbp\n	pushq %r12\n	pushq %r13\n	pushq %r14\n	pushq %r15\n	subq $8, %rsp\n"
	"	movq %rsp, _g_host_rsp(%rip)\n"
	"1:	movw _g_ds(%rip), %ax\n	movw %ax, %ds\n	movw %ax, %es\n"
	"	movw _g_fs(%rip), %ax\n	movw %ax, %fs\n"
	"	movl _g_eax(%rip), %eax\n	movl _g_ecx(%rip), %ecx\n	movl _g_edx(%rip), %edx\n	movl _g_ebx(%rip), %ebx\n"
	"	movl _g_esi(%rip), %esi\n	movl _g_edi(%rip), %edi\n	movl _g_ebp(%rip), %ebp\n	movl _g_esp(%rip), %esp\n"
	"	ljmpl *_g_far(%rip)\n"
	".globl _enter64\n_enter64:\n"
	"	movl %eax, _g_eax(%rip)\n	movl %ecx, _g_ecx(%rip)\n	movl %edx, _g_edx(%rip)\n	movl %ebx, _g_ebx(%rip)\n"
	"	movl %esi, _g_esi(%rip)\n	movl %edi, _g_edi(%rip)\n	movl %ebp, _g_ebp(%rip)\n	movl %esp, _g_esp(%rip)\n"
	"	movq _g_host_rsp(%rip), %rsp\n	cld\n"
	"	callq _call_api\n"
	"	jmp 1b\n");

/* ---- the process ---- */
typedef struct { u32 address, size, flags; } SECTION;
typedef struct { u32 address, stub; } IMPORT;
typedef struct { char *name; u32 address; } EXPORT;
typedef struct
{
	char *path;  /* Windows */
	u32 base, entry, size;
	unsigned char *bytes;
	int n_sections, n_imports, n_exports, loaded;
	SECTION *sections;
	IMPORT *imports;
	EXPORT *exports;
} IMAGE;
typedef struct { u32 start, end; } RANGE;
typedef struct { char *folder, **names; int count, next; } SEARCH;

static char *root, *command, *program, *directory, *environment;
static u32 environment_size;
static IMAGE *images;
static int n_images, n_stubs;
static struct { int count; char *name; } *stubs;
static RANGE heap[4096], regions[8];
static int n_heap, n_regions;
static u32 heap_top, text_at, next_tls, next_handle;
static struct { u32 handle; int file; } files[256];
static struct { u32 handle; SEARCH search; } searches[64];
static int n_files, n_searches;
static char *output;
static size_t output_size, output_room;
static jmp_buf finished;
static u32 exit_code;

static void die(const char *what, const char *more)
{
	fprintf(stderr, "wcchost: %s %s\n", what, more ? more : "");
	_exit(120);
}

/* New, empty memory over the reserved part */
static void map(u32 address, u32 size, int protection)
{
	if (mmap(P(address), size, protection, MAP_FIXED | MAP_PRIVATE | MAP_ANON, -1, 0) == MAP_FAILED)
		die("mmap", strerror(errno));
}

static void protect(u32 address, u32 size, int protection)
{
	if (mprotect(P(address), size, protection))
		die("mprotect", strerror(errno));
}

static void add_output(const void *data, size_t size)
{
	if (output_size + size > output_room)
		output = realloc(output, output_room = (output_size + size) * 2 + 4096);
	memcpy(output + output_size, data, size);
	output_size += size;
}

static u32 fail(u32 code, u32 result)
{
	AT(LAST_ERROR) = code;
	return result;
}

static u32 text(const void *data, u32 size)
{
	u32 at = text_at;
	memcpy(P(at), data, size);
	((char *)P(at))[size] = 0;
	text_at = (text_at + size + 1 + 15) & ~15;
	return at;
}

static u32 put_string(u32 out, u32 size, const char *s)
{
	u32 length = strlen(s) + 1;
	if (length > size)
		return length;
	memcpy(P(out), s, length);
	return length - 1;
}

/* wccemu.py's to_unix(); the name is latin-1, file names here are UTF-8 */
static char *to_unix(const char *name)
{
	static char out[4][8192];
	static int turn;
	char full[4096], *p, *o = out[turn = (turn + 1) & 3], *result = o;
	const char *rest;
	int n = strlen(directory);
	if (strlen(name) > 2000)
		die("path too long:", name);
	if (name[0] && name[1] == ':')
		strcpy(full, name);
	else if (name[0] == '\\' || name[0] == '/')
		sprintf(full, "%.2s%s", directory, name);
	else
	{
		while (n && directory[n - 1] == '\\')
			n--;
		sprintf(full, "%.*s\\%s", n, directory, name);
	}
	for (p = full; *p; p++)
		if (*p == '/')
			*p = '\\';
	if (!strncasecmp(full, "Z:\\fr3-re", 9) && (!full[9] || full[9] == '\\'))
	{
		o = stpcpy(o, root);
		rest = full + 9;
	}
	else if (!strncasecmp(full, "Y:", 2))
		rest = full[2] ? full + 2 : "\\";
	else
	{
		o = stpcpy(o, "/nonexistent/");
		rest = full;
	}
	for (; *rest; rest++)
	{
		unsigned char c = *rest;
		if (c == '\\')
			*o++ = '/';
		else if (c < 0x80)
			*o++ = c;
		else
		{
			*o++ = 0xc0 | c >> 6;
			*o++ = 0x80 | (c & 0x3f);
		}
	}
	*o = 0;
	return result;
}

static int is_directory(const char *path)
{
	struct stat s;
	return !stat(path, &s) && S_ISDIR(s.st_mode);
}

static const char *base_name(const char *path)
{
	const char *slash = strrchr(path, '\\');
	return slash ? slash + 1 : path;
}

static IMAGE *image_of(const char *name)
{
	int i;
	for (i = 0; i < n_images; i++)
		if (!strcasecmp(base_name(images[i].path), name))
			return &images[i];
	return NULL;
}

/* Put an image back to its first state. Its code isn't written again, so Rosetta keeps the translation. */
static void load(IMAGE *image)
{
	int i, fresh = !image->loaded;
	if (fresh)
	{
		map(image->base, image->size, PROT_READ | PROT_WRITE);
		memcpy(P(image->base), image->bytes, image->size);
	}
	for (i = 0; i < image->n_sections; i++)
	{
		SECTION *s = &image->sections[i];
		if (!fresh && s->flags & 0x80000000)  /* writable */
			memcpy(P(s->address), image->bytes + (s->address - image->base), s->size);
	}
	for (i = 0; i < image->n_imports; i++)
		if (AT(image->imports[i].address) != STUBS + 0x100 + image->imports[i].stub * 0x20)
			AT(image->imports[i].address) = STUBS + 0x100 + image->imports[i].stub * 0x20;
	if (fresh)
		for (i = 0; i < image->n_sections; i++)
			if (image->sections[i].flags & 0x20000000)  /* code */
				protect(image->sections[i].address, image->sections[i].size, PROT_READ | PROT_EXEC);
	image->loaded = 1;
	regions[n_regions].start = image->base;
	regions[n_regions++].end = image->base + image->size;
}

static u32 allocate(u32 size)
{
	u32 at = HEAP;
	int i;
	size = (size + 0xfff) & ~0xfff;
	for (i = 0; i < n_heap && at + size > heap[i].start; i++)
		at = (heap[i].end + 0xffff) & ~0xffff;
	if (n_heap == 4096 || at + size > HEAP_END || at + size < at)
		die("out of memory", NULL);
	while (at + size > heap_top)
	{
		map(heap_top, HEAP_CHUNK, PROT_READ | PROT_WRITE);
		heap_top += HEAP_CHUNK;
	}
	memset(P(at), 0, size);
	memmove(heap + i + 1, heap + i, (n_heap++ - i) * sizeof *heap);
	heap[i].start = at;
	heap[i].end = at + size;
	return at;
}

static int file_of(u32 handle)
{
	int i;
	for (i = 0; i < n_files; i++)
		if (files[i].handle == handle)
			return i;
	return -1;
}

static struct tm *local(time_t t)
{
	return localtime(&t);
}

static uint64_t get64(u32 a)
{
	uint64_t x;
	memcpy(&x, P(a), 8);
	return x;
}

static void put64(u32 a, uint64_t x)
{
	memcpy(P(a), &x, 8);
}

static void put16(u32 a, unsigned x)
{
	*(unsigned short *)P(a) = x;
}

static long long floor_seconds(uint64_t t)
{
	return ((long long)t - (long long)FILETIME_1970) / 10000000;  /* the callers cut off what is before 1970 */
}

/* ---- KERNEL32 ---- */
#define S(n) ((char *)P(a[n]))

static u32 LoadLibraryA(u32 *a, u32 *jump)
{
	char name[1024], full[2048];
	const char *folder, *path;
	IMAGE *image;
	int i;
	struct stat s;
	snprintf(name, sizeof name - 4, "%s", S(0));
	if (!strchr(base_name(name), '.'))
		strcat(name, ".dll");
	if (!strcasecmp(base_name(name), "kernel32.dll"))
		return STUBS;
	if (!strcasecmp(base_name(name), "user32.dll"))
		return STUBS + 1;
	image = image_of(base_name(name));
	for (i = 0; image && i < n_regions; i++)
		if (regions[i].start == image->base)
			return image->base;
	for (i = 0; i < 2; i++)
	{
		folder = i ? program : "";
		snprintf(full, sizeof full, "%.*s%s", i ? (int)(base_name(program) - program) : 0, folder, name);
		path = to_unix(full);
		if (!stat(path, &s) && S_ISREG(s.st_mode))
		{
			if (!image || strcasecmp(path, to_unix(image->path)))
				die("not one of the images sent:", path);
			strcpy(image->path, full);  /* same length, but in the spelling asked for: GetModuleFileNameA returns it */
			load(image);
			/* DllMain(base, DLL_PROCESS_ATTACH, 0), returning to code that finishes this call */
			{
				unsigned char code[8] = { 0xb8, 0, 0, 0, 0, 0xc2, 4, 0 };
				memcpy(code + 1, &image->base, 4);
				g_esp -= 16;
				AT(g_esp) = text(code, 8);
				AT(g_esp + 4) = image->base;
				AT(g_esp + 8) = 1;
				AT(g_esp + 12) = 0;
			}
			*jump = image->entry;
			return image->base;
		}
	}
	return fail(MODULE_NOT_FOUND, 0);
}

static u32 GetModuleHandleA(u32 *a)
{
	const char *name;
	IMAGE *image;
	int i;
	if (!a[0])
		return regions[1].start;
	name = base_name(S(0));
	if (!strcasecmp(name, "kernel32.dll"))
		return STUBS;
	if (!strcasecmp(name, "user32.dll"))
		return STUBS + 1;
	image = image_of(name);
	for (i = 0; image && i < n_regions; i++)
		if (regions[i].start == image->base)
			return image->base;
	return 0;
}

static u32 GetModuleFileNameA(u32 *a)
{
	int i, j;
	for (i = 1; i < n_regions; i++)
		for (j = 0; j < n_images; j++)
			if (images[j].base == a[0] && regions[i].start == a[0])
				return put_string(a[1], a[2], images[j].path);
	return put_string(a[1], a[2], program);
}

static u32 GetProcAddress(u32 *a)
{
	int i, j;
	if (a[1] > 0xffff)
	{
		if (a[0] == STUBS)
			for (i = 0; i < n_stubs; i++)
				if (!strcmp(stubs[i].name, S(1)))
					return STUBS + 0x100 + i * 0x20;
		for (i = 0; i < n_images; i++)
			for (j = 0; images[i].base == a[0] && j < images[i].n_exports; j++)
				if (!strcmp(images[i].exports[j].name, S(1)))
					return images[i].exports[j].address;
	}
	return fail(PROC_NOT_FOUND, 0);
}

static u32 VirtualFree(u32 *a)
{
	int i;
	if (a[2] & 0x8000)  /* MEM_RELEASE */
		for (i = 0; i < n_heap; i++)
			if (heap[i].start == a[0])
			{
				memmove(heap + i, heap + i + 1, (--n_heap - i) * sizeof *heap);
				break;
			}
	return 1;
}

static u32 VirtualQuery(u32 *a)
{
	u32 page = a[0] & ~0xfff, info[7] = { page, page, 4, 0x1000, 0x1000, 4, 0x20000 };
	int i;
	for (i = 0; i < n_regions + n_heap; i++)
	{
		RANGE *r = i < n_regions ? &regions[i] : &heap[i - n_regions];
		if (r->start <= page && page < r->end)
		{
			info[1] = r->start;
			info[3] = r->end - page;
			break;
		}
	}
	memcpy(P(a[1]), info, a[2] < 28 ? a[2] : 28);
	return a[2] < 28 ? a[2] : 28;
}

static u32 CreateFileA(u32 *a)
{
	static const int how[] = { 0, O_CREAT | O_EXCL, O_CREAT | O_TRUNC, 0, O_CREAT, O_TRUNC };
	char *path = to_unix(S(0));
	int mode = a[1] & 0x40000000 ? a[1] & 0x80000000 ? O_RDWR : O_WRONLY : O_RDONLY, file;
	if (is_directory(path))
		return fail(5, 0xffffffff);
	file = open(path, mode | how[a[4]] | O_CLOEXEC, 0644);
	if (file < 0)
		return fail(errno == EEXIST ? 80 : FILE_NOT_FOUND, 0xffffffff);
	if (n_files == 256)
		die("too many open files", NULL);
	files[n_files].handle = next_handle += 4;
	files[n_files++].file = file;
	return next_handle;
}

static u32 CloseHandle(u32 *a)
{
	int i = file_of(a[0]);
	if (i >= 0)
	{
		close(files[i].file);
		files[i] = files[--n_files];
	}
	return 1;
}

static u32 ReadFile(u32 *a)
{
	int i = file_of(a[0]);
	ssize_t n;
	if (i < 0)
		return fail(INVALID_HANDLE, 0);
	n = read(files[i].file, P(a[1]), a[2]);
	if (n < 0)
		die("read:", strerror(errno));
	AT(a[3]) = n;
	return 1;
}

static u32 WriteFile(u32 *a)
{
	int i = file_of(a[0]);
	if (a[0] == 0x14 || a[0] == 0x18)
		add_output(P(a[1]), a[2]);
	else if (i < 0)
		return fail(INVALID_HANDLE, 0);
	else if (a[2])
	{
		if (write(files[i].file, P(a[1]), a[2]) != (ssize_t)a[2])
			die("write:", strerror(errno));
	}
	else if (ftruncate(files[i].file, lseek(files[i].file, 0, SEEK_CUR)))  /* writing nothing cuts the file off here */
		die("ftruncate:", strerror(errno));
	AT(a[3]) = a[2];
	return 1;
}

static u32 SetFilePointer(u32 *a)
{
	int i = file_of(a[0]);
	off_t at;
	if (i < 0)
		return fail(INVALID_HANDLE, 0xffffffff);
	at = lseek(files[i].file, (int)a[1], a[3]);
	return at < 0 ? fail(131, 0xffffffff) : (u32)at;
}

static u32 GetFullPathNameA(u32 *a)
{
	char name[2048], joined[4096], full[4096], *parts[512], *p, *next;
	int n = 0, i;
	snprintf(name, sizeof name, "%s", S(0));
	for (p = name; *p; p++)
		if (*p == '/')
			*p = '\\';
	p = name[0] && name[1] == ':' ? name + 2 : name;
	snprintf(joined, sizeof joined, "%s\\%s", *p == '\\' ? "" : directory + 2, p);
	sprintf(full, "%.2s", name[0] && name[1] == ':' ? name : directory);
	for (next = joined; (p = strsep(&next, "\\"));)
	{
		if (!strcmp(p, ".."))
			n -= n > 0;
		else if (*p && strcmp(p, ".") && n < 512)
			parts[n++] = p;
	}
	if (!n)
		strcat(full, "\\");
	for (i = 0; i < n; i++)
		strcat(strcat(full, "\\"), parts[i]);
	if (a[3])
		AT(a[3]) = n ? a[2] + (strrchr(full, '\\') - full) + 1 : 0;
	return put_string(a[2], a[1], full);
}

static u32 SetCurrentDirectoryA(u32 *a)
{
	(void)a;
	die("SetCurrentDirectoryA isn't written yet", NULL);
	return 0;
}

static void found(u32 out, SEARCH *search)
{
	char path[4096];
	const char *name = search->names[search->next++];
	struct stat s;
	uint64_t when;
	int i;
	snprintf(path, sizeof path, "%s/%s", search->folder, name);
	if (stat(path, &s))
		die("stat:", path);
	when = (uint64_t)s.st_mtime * 10000000 + FILETIME_1970;
	memset(P(out), 0, 4 + 24 + 16 + 260 + 14);
	AT(out) = S_ISDIR(s.st_mode) ? 0x10 : 0x20;
	for (i = 0; i < 3; i++)
		put64(out + 4 + i * 8, when);
	AT(out + 28) = (uint64_t)s.st_size >> 32;
	AT(out + 32) = s.st_size;
	snprintf(P(out + 44), 260, "%s", name);
}

static int by_name(const void *x, const void *y)
{
	return strcmp(*(char **)x, *(char **)y);
}

static u32 FindFirstFileA(u32 *a)
{
	char path[8192], *pattern;
	SEARCH search = { 0 };
	struct stat s;
	snprintf(path, sizeof path, "%s", to_unix(S(0)));
	pattern = strrchr(path, '/');
	*pattern++ = 0;
	search.folder = strdup(path);
	search.names = malloc(sizeof(char *) * 65536);
	if (strpbrk(pattern, "*?"))
	{
		DIR *folder = opendir(*path ? path : "/");
		struct dirent *entry;
		while (folder && (entry = readdir(folder)) && search.count < 65536)
			if (strcmp(entry->d_name, ".") && strcmp(entry->d_name, "..") && !fnmatch(pattern, entry->d_name, FNM_CASEFOLD))
				search.names[search.count++] = strdup(entry->d_name);
		if (folder)
			closedir(folder);
		qsort(search.names, search.count, sizeof(char *), by_name);
	}
	else if (!stat(to_unix(S(0)), &s))
		search.names[search.count++] = strdup(pattern);
	if (!search.count)
		return fail(FILE_NOT_FOUND, 0xffffffff);
	if (n_searches == 64)
		die("too many searches", NULL);
	found(a[1], &search);
	searches[n_searches].handle = next_handle += 4;
	searches[n_searches++].search = search;
	return next_handle;
}

static u32 FindNextFileA(u32 *a)
{
	int i;
	for (i = 0; i < n_searches; i++)
		if (searches[i].handle == a[0] && searches[i].search.next < searches[i].search.count)
		{
			found(a[1], &searches[i].search);
			return 1;
		}
	return fail(NO_MORE_FILES, 0);
}

/* A stub jumped here with its number in EAX. Arguments start at [esp + 4]. */
void call_api(void)
{
	u32 number = g_eax, *a = P(g_esp + 4), result = 0, jump = 0, esp = g_esp, back = AT(g_esp);
	const char *n = number < (u32)n_stubs ? stubs[number].name : "?";
	struct tm *t;
	struct stat s;
	long long seconds;
#define IS(x) (!strcmp(n, #x))
	if (IS(WriteFile)) result = WriteFile(a);
	else if (IS(ReadFile)) result = ReadFile(a);
	else if (IS(SetFilePointer)) result = SetFilePointer(a);
	else if (IS(VirtualAlloc)) result = a[0] ? a[0] & ~0xfff : allocate(a[1]);
	else if (IS(VirtualFree)) result = VirtualFree(a);
	else if (IS(VirtualQuery)) result = VirtualQuery(a);
	else if (IS(CreateFileA)) result = CreateFileA(a);
	else if (IS(CloseHandle)) result = CloseHandle(a);
	else if (IS(GetFileType)) result = file_of(a[0]) >= 0 ? 1 : 3;
	else if (IS(GetStdHandle)) result = a[0] == 0xfffffff6 ? 0x10 : a[0] == 0xfffffff5 ? 0x14 : a[0] == 0xfffffff4 ? 0x18 : 0xffffffff;
	else if (IS(ExitProcess) || IS(ExitThread))
	{
		exit_code = a[0];
		longjmp(finished, 1);
	}
	else if (IS(MessageBoxA))
	{
		add_output(S(1), strlen(S(1)));
		add_output("\n", 1);
		result = 1;
	}
	else if (IS(GetCommandLineA)) result = text(command, strlen(command));
	else if (IS(GetEnvironmentStrings)) result = text(environment, environment_size);
	else if (IS(GetModuleHandleA)) result = GetModuleHandleA(a);
	else if (IS(GetModuleFileNameA)) result = GetModuleFileNameA(a);
	else if (IS(LoadLibraryA)) result = LoadLibraryA(a, &jump);
	else if (IS(GetProcAddress)) result = GetProcAddress(a);
	else if (IS(TlsAlloc)) result = next_tls++;
	else if (IS(GlobalMemoryStatus))
	{
		static const u32 status[8] = { 32, 50, 0x7fffffff, 0x7fffffff, 0x7fffffff, 0x7fffffff, 0x7ffe0000, 0x7f000000 };
		memcpy(S(0), status, 32);
	}
	else if (IS(GetCPInfo))
	{
		memset(S(1), 0, 18);
		AT(a[1]) = 1;
		S(1)[4] = '?';
		result = 1;
	}
	else if (IS(GetLocalTime))
	{
		t = local(time(NULL));
		put16(a[0], t->tm_year + 1900), put16(a[0] + 2, t->tm_mon + 1), put16(a[0] + 4, t->tm_wday), put16(a[0] + 6, t->tm_mday);
		put16(a[0] + 8, t->tm_hour), put16(a[0] + 10, t->tm_min), put16(a[0] + 12, t->tm_sec), put16(a[0] + 14, 0);
	}
	else if (IS(GetTimeZoneInformation))
	{
		tzset();
		memset(S(0), 0, 172);
		AT(a[0]) = timezone / 60;
	}
	else if (IS(FileTimeToLocalFileTime) || IS(LocalFileTimeToFileTime))
	{
		seconds = floor_seconds(get64(a[0]));
		seconds = local(seconds < 0 ? 0 : seconds)->tm_gmtoff * 10000000ll;
		put64(a[1], get64(a[0]) + (IS(FileTimeToLocalFileTime) ? seconds : -seconds));
		result = 1;
	}
	else if (IS(FileTimeToDosDateTime))
	{
		time_t when = floor_seconds(get64(a[0]));
		if (when < 315532800)
			when = 315532800;
		t = gmtime(&when);
		put16(a[1], (t->tm_year - 80) << 9 | (t->tm_mon + 1) << 5 | t->tm_mday);
		put16(a[2], t->tm_hour << 11 | t->tm_min << 5 | t->tm_sec / 2);
		result = 1;
	}
	else if (IS(DosDateTimeToFileTime))
	{
		struct tm d = { 0 };
		d.tm_year = (a[0] >> 9 & 127) + 80, d.tm_mon = (int)(a[0] >> 5 & 15) - 1, d.tm_mday = a[0] & 31;
		d.tm_hour = a[1] >> 11 & 31, d.tm_min = a[1] >> 5 & 63, d.tm_sec = (a[1] & 31) * 2;
		put64(a[2], (uint64_t)timegm(&d) * 10000000 + FILETIME_1970);
		result = 1;
	}
	else if (IS(DeleteFileA)) result = unlink(to_unix(S(0))) ? fail(FILE_NOT_FOUND, 0) : 1;
	else if (IS(GetFileAttributesA)) result = stat(to_unix(S(0)), &s) ? fail(FILE_NOT_FOUND, 0xffffffff) : S_ISDIR(s.st_mode) ? 0x10 : 0x20;
	else if (IS(GetFullPathNameA)) result = GetFullPathNameA(a);
	else if (IS(GetCurrentDirectoryA)) result = put_string(a[1], a[0], directory);
	else if (IS(SetCurrentDirectoryA)) result = SetCurrentDirectoryA(a);
	else if (IS(FindFirstFileA)) result = FindFirstFileA(a);
	else if (IS(FindNextFileA)) result = FindNextFileA(a);
	else if (IS(FindClose)) result = 1;
	else die("wcc386 crashed or called", n);
	g_eax = result;
	if (jump)
		g_far.eip = jump;  /* LoadLibraryA has set the stack */
	else
	{
		g_far.eip = back;
		g_esp = esp + 4 + 4 * stubs[number].count;
	}
}

/* ---- requests ---- */
static void get(void *to, size_t size)
{
	char *p = to;
	ssize_t n;
	while (size)
	{
		n = read(0, p, size);
		if (n <= 0)
			_exit(n < 0);
		p += n;
		size -= n;
	}
}

static u32 get_number(void)
{
	u32 x;
	get(&x, 4);
	return x;
}

static char *get_string(u32 *size)
{
	u32 n = get_number();
	char *s = malloc(n + 1);
	get(s, n);
	s[n] = 0;
	if (size)
		*size = n;
	return s;
}

static void crashed(int signal)
{
	(void)signal;
	_exit(121);  /* wccemu.py repeats the run in the emulator, which tells what happened */
}

static void put(const void *from, size_t size)
{
	const char *p = from;
	ssize_t n;
	while (size)
	{
		n = write(1, p, size);
		if (n <= 0)
			_exit(1);
		p += n;
		size -= n;
	}
}

/* Rosetta takes two kinds only: code from 0 to 4 GB, and data of up to a page (the thread block that FS points to). */
static int descriptor(int index, u32 base, int kind)
{
	union ldt_entry d;
	int code = kind == DESC_CODE_READ;
	memset(&d, 0, sizeof d);
	d.code.limit00 = code ? 0xffff : 0xfff, d.code.limit16 = code ? 0xf : 0, d.code.granular = code;
	d.code.type = kind, d.code.dpl = 3, d.code.present = 1, d.code.opsz = 1;
	d.code.base00 = base, d.code.base16 = base >> 16, d.code.base24 = base >> 24;
	if (i386_set_ldt(index, &d, 1) < 0)
		die("i386_set_ldt:", strerror(errno));
	return index << 3 | 7;
}

static void start(void)
{
	int i, j;
	u32 at;
	map(STACK, STACK_SIZE, PROT_READ | PROT_WRITE);
	map(STUBS, 0x10000, PROT_READ | PROT_WRITE);
	map(SYSTEM, 0x10000, PROT_READ | PROT_WRITE | PROT_EXEC);
	heap_top = HEAP;
	root = get_string(NULL);
	n_stubs = get_number();
	stubs = calloc(n_stubs, sizeof *stubs);
	for (i = 0; i < n_stubs; i++)
	{
		unsigned char gate[12] = { 0xb8, 0, 0, 0, 0, 0xea, 0, 0, 0, 0, 0x2b, 0 };  /* mov eax, i; jmp 2bh:GATE (64-bit code) */
		char *code;
		stubs[i].name = get_string(NULL);
		stubs[i].count = get_number();
		code = get_string(&at);
		memcpy(gate + 1, &i, 4);
		*(u32 *)(gate + 6) = GATE;
		memcpy(P(STUBS + 0x100 + i * 0x20), at ? (void *)code : gate, at ? at : 12);
		free(code);
	}
	{
		unsigned char jump[13] = { 0x49, 0xbb, 0, 0, 0, 0, 0, 0, 0, 0, 0x41, 0xff, 0xe3 };  /* mov r11, enter64; jmp r11 */
		void *to = (void *)enter64;
		memcpy(jump + 2, &to, 8);
		memcpy(P(GATE), jump, 13);
	}
	protect(STUBS, 0x10000, PROT_READ | PROT_EXEC);
	n_images = get_number();
	images = calloc(n_images, sizeof *images);
	for (i = 0; i < n_images; i++)
	{
		IMAGE *m = &images[i];
		m->path = get_string(NULL);
		m->base = get_number();
		m->entry = get_number();
		m->bytes = (unsigned char *)get_string(&m->size);
		m->sections = calloc((m->n_sections = get_number()) + 1, sizeof *m->sections);
		get(m->sections, m->n_sections * sizeof *m->sections);
		m->imports = calloc((m->n_imports = get_number()) + 1, sizeof *m->imports);
		get(m->imports, m->n_imports * sizeof *m->imports);
		m->exports = calloc((m->n_exports = get_number()) + 1, sizeof *m->exports);
		for (j = 0; j < m->n_exports; j++)
		{
			m->exports[j].name = get_string(NULL);
			m->exports[j].address = get_number();
		}
	}
	g_far.cs = descriptor(8, 0, DESC_CODE_READ);
	g_fs = descriptor(9, SYSTEM, DESC_DATA_WRITE | 1);
}

int main(void)
{
	u32 system[7] = { 0xffffffff, STACK + STACK_SIZE, STACK, 0, 0, 0, SYSTEM };
	static const int signals[] = { SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGTRAP };
	stack_t stack = { .ss_sp = malloc(65536), .ss_size = 65536 };
	struct sigaction action = { .sa_handler = crashed, .sa_flags = SA_ONSTACK };
	int i;
	sigaltstack(&stack, NULL);
	for (i = 0; i < 5; i++)
		sigaction(signals[i], &action, NULL);
	map(0x1000, 0x7ffff000, PROT_NONE);
	start();
	while (1)
	{
		u32 used = 0;
		command = get_string(NULL);
		program = get_string(NULL);
		directory = get_string(NULL);
		environment = get_string(&environment_size);
		memset(P(STACK), 0, STACK_SIZE);
		memset(P(SYSTEM), 0, 0x10000);
		memcpy(P(SYSTEM), system, sizeof system);
		n_heap = n_files = n_searches = output_size = 0;
		text_at = TEXT, next_tls = 0, next_handle = 0x100;
		regions[0].start = STACK, regions[0].end = STACK + STACK_SIZE, n_regions = 1;
		load(&images[0]);
		g_eax = g_ecx = g_edx = g_ebx = g_esi = g_edi = g_ebp = 0;
		g_esp = STACK + STACK_SIZE - 0x100;
		g_far.eip = images[0].entry;
		__asm__ volatile("fninit");
		if (!setjmp(finished))
			run32();
		while (n_files)
			close(files[--n_files].file);
		put(&exit_code, 4);
		used = output_size;
		put(&used, 4);
		put(output, output_size);
		free(command), free(program), free(directory), free(environment);
	}
}
