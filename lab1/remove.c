/*
 * Лабораторная 1 (средний вариант). Рекурсивное удаление каталога.
 * Используются только функции из раздела 1.2: unlink, rmdir, scandir.
 *
 * Сборка:  gcc -Wall -Wextra -o remove remove.c
 * Запуск:  ./remove a
 *
 * Как отличаем файл от каталога без stat (его нет в разрешённом списке):
 * сначала пробуем unlink. Для файла, жёсткой или символьной ссылки он
 * сработает. Для каталога unlink вернёт ошибку (EISDIR в Linux, EPERM в macOS),
 * тогда читаем каталог через scandir, удаляем содержимое и делаем rmdir.
 * Символьная ссылка на каталог удаляется как ссылка, и мы не уходим по ней
 * внутрь целевого каталога.
 */
#define _DEFAULT_SOURCE
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#ifndef PATH_MAX
#define PATH_MAX 4096
#endif

/* фильтр для scandir: пропускаем "." и ".." */
static int not_dots(const struct dirent *e)
{
    return strcmp(e->d_name, ".") != 0 && strcmp(e->d_name, "..") != 0;
}

static int remove_tree(const char *path)
{
    if (unlink(path) == 0)
        return 0; /* это был файл или ссылка */

    if (errno != EISDIR && errno != EPERM) {
        perror(path);
        return -1;
    }

    struct dirent **list;
    int n = scandir(path, &list, not_dots, alphasort);
    if (n == -1) {
        perror(path);
        return -1;
    }

    int rc = 0;
    for (int i = 0; i < n; i++) {
        char child[PATH_MAX];
        int len = snprintf(child, sizeof child, "%s/%s", path, list[i]->d_name);
        if (len < 0 || (size_t)len >= sizeof child) {
            fprintf(stderr, "%s/%s: путь слишком длинный\n", path, list[i]->d_name);
            rc = -1;
        } else if (remove_tree(child) == -1) {
            rc = -1;
        }
        free(list[i]);
    }
    free(list);

    if (rc == 0 && rmdir(path) == -1) {
        perror(path);
        rc = -1;
    }
    return rc;
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Использование: %s <каталог>\n", argv[0]);
        return EXIT_FAILURE;
    }
    if (remove_tree(argv[1]) == -1)
        return EXIT_FAILURE;

    printf("%s удалён\n", argv[1]);
    return 0;
}
