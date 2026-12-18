#define _XOPEN_SOURCE 700

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <grp.h>
#include <inttypes.h>
#include <pwd.h>
#include <stdio.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

/* Первый символ строки с правами показывает тип записи. */
static char file_type(mode_t mode)
{
    if (S_ISDIR(mode))  return 'd';
    if (S_ISLNK(mode))  return 'l';
    if (S_ISCHR(mode))  return 'c';
    if (S_ISBLK(mode))  return 'b';
    if (S_ISFIFO(mode)) return 'p';
    if (S_ISSOCK(mode)) return 's';
    return '-';
}

/* fd — номер открытого каталога, name — имя записи в этом каталоге. */
static int print_long(int fd, const char *name)
{
    struct stat info;

    /* Для ссылки получаем сведения о самой ссылке. */
    if (fstatat(fd, name, &info, AT_SYMLINK_NOFOLLOW) == -1) {
        perror(name);
        return 1;
    }

    /* mode хранит и тип записи, и её права. */
    mode_t mode = info.st_mode;
    const mode_t bits[] = {
        S_IRUSR, S_IWUSR, S_IXUSR,
        S_IRGRP, S_IWGRP, S_IXGRP,
        S_IROTH, S_IWOTH, S_IXOTH
    };
    const char letters[] = "rwxrwxrwx";
    char permissions[] = "----------";

    permissions[0] = file_type(mode);
    for (size_t i = 0; i < sizeof bits / sizeof bits[0]; i++) {
        if (mode & bits[i]) {
            permissions[i + 1] = letters[i];
        }
    }

    /* Особые биты меняют букву на месте x. */
    if (mode & S_ISUID) {
        permissions[3] = (mode & S_IXUSR) ? 's' : 'S';
    }
    if (mode & S_ISGID) {
        permissions[6] = (mode & S_IXGRP) ? 's' : 'S';
    }
    if (mode & S_ISVTX) {
        permissions[9] = (mode & S_IXOTH) ? 't' : 'T';
    }

    printf("%s %ju ", permissions, (uintmax_t)info.st_nlink);

    /* Если имя владельца или группы неизвестно, печатаем их номер. */
    struct passwd *owner = getpwuid(info.st_uid);
    if (owner != NULL) {
        printf("%s ", owner->pw_name);
    } else {
        printf("%ju ", (uintmax_t)info.st_uid);
    }

    struct group *group = getgrgid(info.st_gid);
    if (group != NULL) {
        printf("%s ", group->gr_name);
    } else {
        printf("%ju ", (uintmax_t)info.st_gid);
    }

    /* last_change — время изменения файла, date — готовая строка. */
    struct tm *last_change = localtime(&info.st_mtime);
    char date[32];
    const char *date_text = "?";
    if (last_change != NULL &&
        strftime(date, sizeof date, "%Y-%m-%d %H:%M", last_change) != 0) {
        date_text = date;
    }

    printf("%jd %s %s\n", (intmax_t)info.st_size, date_text, name);
    return 0;
}

int main(int argc, char *argv[])
{
    /* long_format включает подробный вывод, option — очередной ключ. */
    int long_format = 0;
    int option;
    while ((option = getopt(argc, argv, "l")) != -1) {
        if (option != 'l') {
            /* Сообщение о неизвестном ключе уже вывел getopt. */
            return 1;
        }
        long_format = 1;
    }

    /* optind указывает на первый аргумент после ключей. */
    if (argc - optind > 1) {
        fprintf(stderr, "Использование: %s [-l] [папка]\n", argv[0]);
        return 1;
    }

    const char *path = ".";
    if (optind < argc) {
        path = argv[optind];
    }

    DIR *dir = opendir(path);
    if (dir == NULL) {
        perror(path);
        return 1;
    }

    /* status равен 1, если произошла ошибка хотя бы с одной записью. */
    int status = 0;
    while (1) {
        /* Обнуляем код ошибки, чтобы отличить конец списка от ошибки. */
        errno = 0;
        struct dirent *entry = readdir(dir);
        if (entry == NULL) {
            if (errno != 0) {
                perror("readdir");
                status = 1;
            }
            break;
        }

        /* Скрытые имена пропускаем в обоих режимах. */
        if (entry->d_name[0] == '.') {
            continue;
        }

        if (long_format) {
            /* dirfd даёт номер каталога, относительно которого ищем имя. */
            if (print_long(dirfd(dir), entry->d_name) != 0) {
                status = 1;
            }
        } else {
            puts(entry->d_name);
        }
    }

    if (closedir(dir) != 0) {
        perror("closedir");
        status = 1;
    }

    return status;
}
