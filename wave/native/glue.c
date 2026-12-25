#define _GNU_SOURCE

#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>

void *wave_lock_new(void) {
    pthread_mutex_t *lock = malloc(sizeof *lock);
    if (!lock) return NULL;
    pthread_mutexattr_t attributes;
    pthread_mutexattr_init(&attributes);
    pthread_mutexattr_settype(&attributes, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(lock, &attributes);
    pthread_mutexattr_destroy(&attributes);
    return lock;
}

void wave_lock_enter(void *lock) {
    pthread_mutex_lock(lock);
}

void wave_lock_leave(void *lock) {
    pthread_mutex_unlock(lock);
}

void wave_lock_free(void *lock) {
    pthread_mutex_destroy(lock);
    free(lock);
}

void *wave_samples_new(int64_t count) {
    return calloc(count > 0 ? (size_t) count : 1, sizeof(float));
}

void wave_samples_free(void *memory) {
    free(memory);
}

uint64_t wave_next_id(void) {
    static uint64_t last;
    return __atomic_add_fetch(&last, 1, __ATOMIC_RELAXED);
}

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

void *wave_bytes_resize(void *memory, int64_t size) {
    return realloc(memory, size > 0 ? (size_t) size : 1);
}

int wave_file_open(const char *path, int write) {
    int flags = write ? O_RDWR | O_CREAT | O_TRUNC | O_CLOEXEC : O_RDONLY | O_CLOEXEC;
    return open(path, flags, 0666);
}

int64_t wave_file_read(int fd, void *data, int64_t size) {
    int64_t done = 0;
    while (done < size) {
        ssize_t got = read(fd, (char *) data + done, (size_t) (size - done));
        if (got < 0 && errno == EINTR) continue;
        if (got < 0) return done > 0 ? done : -1;
        if (got == 0) break;
        done += got;
    }
    return done;
}

int wave_file_write(int fd, const void *data, int64_t size) {
    int64_t done = 0;
    while (done < size) {
        ssize_t put = write(fd, (const char *) data + done, (size_t) (size - done));
        if (put < 0 && errno == EINTR) continue;
        if (put <= 0) return 0;
        done += put;
    }
    return 1;
}

int wave_file_seek(int fd, int64_t offset) {
    return lseek(fd, offset, SEEK_SET) == offset;
}

int wave_file_close(int fd) {
    return close(fd) == 0;
}

int wave_file_stat(const char *path, int64_t *size, int64_t *modified) {
    struct stat st;
    if (stat(path, &st) != 0) return 0;
    *size = st.st_size;
    *modified = st.st_mtime;
    return 1;
}

void *wave_file_map(const char *path, int64_t *size) {
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    *size = -1;
    if (fd < 0) return NULL;
    struct stat st;
    void *map = NULL;
    if (fstat(fd, &st) == 0) {
        *size = st.st_size;
        if (st.st_size > 0) {
            map = mmap(NULL, (size_t) st.st_size, PROT_READ, MAP_SHARED, fd, 0);
            if (map == MAP_FAILED) {
                map = NULL;
                *size = -2;
            }
        }
    }
    close(fd);
    return map;
}

void wave_file_unmap(void *map, int64_t size) {
    munmap(map, (size_t) size);
}

int wave_make_dirs(const char *path, int mode) {
    char *copy = strdup(path);
    if (!copy) return 0;
    for (char *at = copy + 1; *at; at++) {
        if (*at != '/') continue;
        *at = 0;
        mkdir(copy, (mode_t) mode);
        *at = '/';
    }
    int ok = mkdir(copy, (mode_t) mode) == 0 || errno == EEXIST;
    free(copy);
    return ok;
}

const char *wave_error_text(void) {
    return strerror(errno);
}

int wave_local_time(const char *format, char *out, int size) {
    time_t now = time(NULL);
    struct tm parts;
    localtime_r(&now, &parts);
    return (int) strftime(out, (size_t) size, format, &parts);
}

float wave_single_from_bits(uint32_t bits) {
    float value;
    memcpy(&value, &bits, sizeof value);
    return value;
}

#include <sys/eventfd.h>
#include <sys/syscall.h>

typedef struct post {
    struct post *next;
    uint64_t signal;
    int64_t whole;
    double real;
    char *text;
} post;

static pthread_mutex_t post_lock = PTHREAD_MUTEX_INITIALIZER;
static post *post_first;
static post *post_last;
static int post_fd = -1;
static long post_thread;

int wave_post_open(void) {
    pthread_mutex_lock(&post_lock);
    if (post_fd < 0) {
        post_fd = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
        post_thread = syscall(SYS_gettid);
    }
    int fd = post_fd;
    pthread_mutex_unlock(&post_lock);
    return fd;
}

int wave_post_is_home(void) {
    return post_thread == 0 || post_thread == syscall(SYS_gettid);
}

static _Thread_local int post_ended;

void wave_post_end(void) {
    post_ended = 1;
}

int wave_post_has_ended(void) {
    return post_ended;
}

int wave_post_is_open(void) {
    return post_fd >= 0;
}

void wave_post_send(uint64_t signal, int64_t whole, double real, const char *text) {
    if (post_fd < 0) return;
    post *entry = calloc(1, sizeof *entry);
    if (!entry) return;
    entry->signal = signal;
    entry->whole = whole;
    entry->real = real;
    entry->text = text ? strdup(text) : NULL;
    pthread_mutex_lock(&post_lock);
    if (post_last) post_last->next = entry;
    else post_first = entry;
    post_last = entry;
    pthread_mutex_unlock(&post_lock);
    uint64_t one = 1;
    if (write(post_fd, &one, sizeof one) < 0) return;
}

void *wave_post_take(uint64_t *signal, int64_t *whole, double *real) {
    uint64_t count;
    if (read(post_fd, &count, sizeof count) < 0) errno = 0;
    pthread_mutex_lock(&post_lock);
    post *entry = post_first;
    if (entry) {
        post_first = entry->next;
        if (!post_first) post_last = NULL;
    }
    pthread_mutex_unlock(&post_lock);
    if (!entry) return NULL;
    *signal = entry->signal;
    *whole = entry->whole;
    *real = entry->real;
    return entry;
}

const char *wave_post_text(void *entry) {
    return ((post *) entry)->text;
}

void wave_post_free(void *entry) {
    free(((post *) entry)->text);
    free(entry);
}

int wave_collate(const char *a, const char *b) {
    return strcoll(a, b);
}

static pthread_mutex_t catalog_lock = PTHREAD_MUTEX_INITIALIZER;
static char *catalog_plugins;
static char *catalog_problems;
static uint64_t catalog_version;

void wave_catalog_store(const char *plugins, const char *problems) {
    pthread_mutex_lock(&catalog_lock);
    free(catalog_plugins);
    free(catalog_problems);
    catalog_plugins = strdup(plugins);
    catalog_problems = strdup(problems);
    catalog_version++;
    pthread_mutex_unlock(&catalog_lock);
}

uint64_t wave_catalog_version(void) {
    pthread_mutex_lock(&catalog_lock);
    uint64_t version = catalog_version;
    pthread_mutex_unlock(&catalog_lock);
    return version;
}

char *wave_catalog_read(int problems) {
    pthread_mutex_lock(&catalog_lock);
    const char *text = problems ? catalog_problems : catalog_plugins;
    char *copy = strdup(text ? text : "");
    pthread_mutex_unlock(&catalog_lock);
    return copy;
}

#include "plugins/waveplug.h"

char *wave_plugin_scan(const char *format, const char *path, int timeout_ms, uint64_t *error) {
    char *failure = NULL;
    char *found = wp_scan_isolated(format, path, timeout_ms, &failure);
    *error = (uint64_t) (uintptr_t) failure;
    return found;
}

void *wave_plugin_open(const char *kind, const char *path, int rate, int channels, int max_block, int isolated, uint64_t *error) {
    char *failure = NULL;
    void *instance = wp_instance_open(kind, path, rate, channels, max_block, isolated, &failure);
    *error = (uint64_t) (uintptr_t) failure;
    return instance;
}

int wave_plugin_restart(void *instance, uint64_t *error) {
    char *failure = NULL;
    int result = wp_instance_restart(instance, &failure);
    *error = (uint64_t) (uintptr_t) failure;
    return result;
}

int wave_plugin_show_ui(void *instance, int show, uint64_t *error) {
    char *failure = NULL;
    int result = wp_instance_show_native_ui(instance, show, &failure);
    *error = (uint64_t) (uintptr_t) failure;
    return result;
}

void *wave_plugin_state(void *instance, int64_t *size) {
    uint8_t *data = NULL;
    size_t length = 0;
    *size = 0;
    if (wp_instance_save_state(instance, &data, &length) != 0) return NULL;
    *size = (int64_t) length;
    return data;
}

static uint32_t rotl32(uint32_t value, int bits) {
    return (value << bits) | (value >> (32 - bits));
}

static void sha1_block(uint32_t state[5], const uint8_t *block) {
    uint32_t w[80];
    for (int i = 0; i < 16; i++)
        w[i] = ((uint32_t) block[i * 4] << 24) | ((uint32_t) block[i * 4 + 1] << 16) | ((uint32_t) block[i * 4 + 2] << 8) | block[i * 4 + 3];
    for (int i = 16; i < 80; i++) w[i] = rotl32(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    uint32_t a = state[0], b = state[1], c = state[2], d = state[3], e = state[4];
    for (int i = 0; i < 80; i++) {
        uint32_t f, k;
        if (i < 20) {
            f = (b & c) | (~b & d);
            k = 0x5a827999;
        } else if (i < 40) {
            f = b ^ c ^ d;
            k = 0x6ed9eba1;
        } else if (i < 60) {
            f = (b & c) | (b & d) | (c & d);
            k = 0x8f1bbcdc;
        } else {
            f = b ^ c ^ d;
            k = 0xca62c1d6;
        }
        uint32_t t = rotl32(a, 5) + f + e + k + w[i];
        e = d;
        d = c;
        c = rotl32(b, 30);
        b = a;
        a = t;
    }
    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
    state[4] += e;
}

void wave_sha1(const char *text, char *out) {
    uint32_t state[5] = { 0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476, 0xc3d2e1f0 };
    size_t length = strlen(text);
    size_t whole = length / 64;
    for (size_t i = 0; i < whole; i++) sha1_block(state, (const uint8_t *) text + i * 64);
    uint8_t tail[128] = { 0 };
    size_t rest = length - whole * 64;
    memcpy(tail, text + whole * 64, rest);
    tail[rest] = 0x80;
    size_t size = rest + 9 > 64 ? 128 : 64;
    uint64_t bits = (uint64_t) length * 8;
    for (int i = 0; i < 8; i++) tail[size - 1 - i] = (uint8_t) (bits >> (8 * i));
    sha1_block(state, tail);
    if (size == 128) sha1_block(state, tail + 64);
    for (int i = 0; i < 5; i++) snprintf(out + i * 8, 9, "%08x", state[i]);
}

int wave_file_rename(const char *from, const char *to) {
    return rename(from, to);
}

/* 1 for a regular file, 2 for a directory, 0 for anything else. */
int wave_file_kind(const char *path) {
    struct stat st;
    if (stat(path, &st) != 0) return 0;
    if (S_ISREG(st.st_mode)) return 1;
    return S_ISDIR(st.st_mode) ? 2 : 0;
}

/* Makes a private directory from a template ending in XXXXXX, changed in place. */
int wave_make_temporary(char *pattern) {
    return mkdtemp(pattern) != NULL;
}

int wave_remove_directory(const char *path) {
    return rmdir(path) == 0;
}

/* Directory of the system configuration the program was built for. */
#ifndef WAVE_SYSCONFDIR
#define WAVE_SYSCONFDIR "/etc"
#endif
const char *wave_system_config(void) {
    return WAVE_SYSCONFDIR;
}
