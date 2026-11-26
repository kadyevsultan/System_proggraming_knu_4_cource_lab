/*
 * Лабораторная 1. Создание заданной структуры каталогов.
 * Используются только функции из раздела 1.2 методички:
 * open, close, read, write, ftruncate, mkdir, link, symlink, chdir.
 *
 * Сборка:  gcc -Wall -Wextra -o create create.c
 * Запуск:  ./create            (создаёт структуру в текущем каталоге)
 *          ./create <каталог>  (сначала chdir в указанный каталог)
 * Проверка: ls -lR a   (или tree a), ls -li a/b a/e (одинаковый inode у жёсткой ссылки)
 */
#define _DEFAULT_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

/* Любой вызов вернул -1: печатаем причину (errno) и выходим */
#define CHECK(expr, what)                                                      \
    do {                                                                       \
        if ((expr) == -1) {                                                    \
            perror(what);                                                      \
            exit(EXIT_FAILURE);                                                \
        }                                                                      \
    } while (0)

/* write может записать меньше, чем просили, поэтому пишем в цикле */
static void write_all(int fd, const char *buf, size_t n, const char *path)
{
    while (n > 0) {
        ssize_t w = write(fd, buf, n);
        if (w == -1) {
            if (errno == EINTR)
                continue;
            perror(path);
            exit(EXIT_FAILURE);
        }
        buf += w;
        n -= (size_t)w;
    }
}

/* O_EXCL: гарантирует, что файл новый, а не перезаписан старый */
static int create_file(const char *path)
{
    int fd = open(path, O_WRONLY | O_CREAT | O_EXCL, S_IRWXU);
    CHECK(fd, path);
    return fd;
}

/* ---------- «кирпичики», из которых собирается любое задание ---------- */

/* каталог */
static void mk_dir(const char *path)
{
    CHECK(mkdir(path, S_IRWXU), path);
}

/* пустой файл */
static void mk_empty(const char *path)
{
    close(create_file(path));
}

/* файл со строкой (добавляем \n, чтобы совпадало с `echo text > file`) */
static void mk_text(const char *path, const char *text)
{
    int fd = create_file(path);
    write_all(fd, text, strlen(text), path);
    write_all(fd, "\n", 1, path);
    close(fd);
}

/* файл заданного размера, заполненный нулями */
static void mk_zero(const char *path, off_t size)
{
    int fd = create_file(path);
    CHECK(ftruncate(fd, size), path);
    close(fd);
}

/* файл заданного размера со случайными данными из /dev/urandom */
static void mk_random(const char *path, size_t size)
{
    int src = open("/dev/urandom", O_RDONLY);
    CHECK(src, "/dev/urandom");
    int fd = create_file(path);

    char buf[4096];
    while (size > 0) {
        size_t chunk = size < sizeof buf ? size : sizeof buf;
        ssize_t r = read(src, buf, chunk);
        CHECK(r, "/dev/urandom");
        write_all(fd, buf, (size_t)r, path);
        size -= (size_t)r;
    }
    close(fd);
    close(src);
}

/*
 * Символьная ссылка.
 * ВАЖНО: относительный target отсчитывается от каталога, где лежит ССЫЛКА,
 * а не от текущего каталога. Ссылка a/d на a/c: mk_symlink("c", "a/d").
 */
static void mk_symlink(const char *target, const char *linkpath)
{
    CHECK(symlink(target, linkpath), linkpath);
}

/* Жёсткая ссылка: оба пути от текущего каталога, исходный файл уже должен существовать */
static void mk_hardlink(const char *existing, const char *newpath)
{
    CHECK(link(existing, newpath), newpath);
}

int main(int argc, char *argv[])
{
    if (argc > 1)
        CHECK(chdir(argv[1]), argv[1]);

    /* ===== ЗДЕСЬ МЕНЯЕТСЯ СТРУКТУРА ПОД ЗАДАНИЕ ПРЕПОДАВАТЕЛЯ =====
     * Порядок: сначала каталоги, потом файлы, потом ссылки на них.
     *
     * Пример из методички:
     * a/b/cat.txt ("catts")
     *  /c/dog.txt (пустой)
     *  /d         (ссылка на c)
     *  /e/f.txt   (жёсткая ссылка на b/cat.txt)
     *  /g.bin     (500 байт, случайный)
     *  /h.bin     (35 байт, нули)
     */
    mk_dir("a");
    mk_dir("a/b");
    mk_dir("a/c");
    mk_dir("a/e");

    mk_text("a/b/cat.txt", "catts");
    mk_empty("a/c/dog.txt");
    mk_random("a/g.bin", 500);
    mk_zero("a/h.bin", 35);

    mk_symlink("c", "a/d");
    mk_hardlink("a/b/cat.txt", "a/e/f.txt");
    /* ============================================================== */

    puts("Структура создана. Проверка: ls -lR a");
    return 0;
}
