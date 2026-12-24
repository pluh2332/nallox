#include <dirent.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static void mk(const char *target, const char *name)
{
	char p[PATH_MAX], *s;
	snprintf(p, sizeof p, "%s", name);
	for (s = p; (s = strchr(s, '/')); *s++ = '/') {
		*s = 0;
		mkdir(p, 0755);
	}
	symlink(target, name);	/* never overwrites */
}

static void scan(const char *rel)
{
	DIR *d = opendir(*rel ? rel : ".");
	struct dirent *e;
	struct stat st;
	char p[PATH_MAX];

	if (!d)
		return;
	while ((e = readdir(d))) {
		if (e->d_name[0] == '.')
			continue;
		snprintf(p, sizeof p, "%s%s%s", rel, *rel ? "/" : "", e->d_name);
		if (lstat(p, &st))
			continue;
		if (S_ISDIR(st.st_mode))
			scan(p);
		else if (*rel)
			mk(p, e->d_name);
	}
	closedir(d);
}

__attribute__((constructor)) static void fwlink(void)
{
	char line[2 * PATH_MAX], name[PATH_MAX], target[PATH_MAX];
	int old, fd;
	FILE *f;

	/* /dev is empty again after a reboot, so this runs once per boot */
	fd = open("/dev/.n-dev-fw", O_CREAT | O_EXCL | O_WRONLY, 0600);
	if (fd < 0)
		return;
	close(fd);
	old = open(".", O_RDONLY);
	if (chdir("/lib/firmware") == 0) {
		if ((f = fopen("WHENCE", "r"))) {
			while (fgets(line, sizeof line, f))
				if (sscanf(line, "Link: %4095s -> %4095s", name, target) == 2)
					mk(target, name);
			fclose(f);
		}
		scan("");
	}
	fchdir(old);
	close(old);
}
