#include "ft_ls.h"

int	num_len(long n) {
	int	len;

	if (n <= 0)
		len = 1;
	else
		len = 0;
	while (n) {
		n /= 10;
		len++;
	}
	return (len);
}

void	put_long(long n) {
	char	buf[21];
	int		i;
	int		neg;

	neg = (n < 0);
	i = 21;
	if (n == 0)
		buf[--i] = '0';
	while (n) {
		buf[--i] = '0' + (neg ? -(n % 10) : n % 10);
		n /= 10;
	}
	if (neg)
		buf[--i] = '-';
	write(1, buf + i, 21 - i);
}

void	print_pad(int width, int len) {
	while (len < width) {
		write(1, " ", 1);
		len++;
	}
}

static char	file_type(unsigned int mode) {
	if (S_ISDIR(mode))
		return ('d');
	if (S_ISLNK(mode))
		return ('l');
	if (S_ISCHR(mode))
		return ('c');
	if (S_ISBLK(mode))
		return ('b');
	if (S_ISFIFO(mode))
		return ('p');
	if (S_ISSOCK(mode))
		return ('s');
	return ('-');
}

static char	special_bit(unsigned int mode, unsigned int exec,
		unsigned int special, char c) {
	if (mode & special) {
		if (mode & exec)
			return (c);
		return (c - 'a' + 'A');
	}
	if (mode & exec)
		return ('x');
	return ('-');
}

void	print_permissions(unsigned int mode) {
	char	str[11];

	str[0] = file_type(mode);
	str[1] = (mode & S_IRUSR) ? 'r' : '-';
	str[2] = (mode & S_IWUSR) ? 'w' : '-';
	str[3] = special_bit(mode, S_IXUSR, S_ISUID, 's');
	str[4] = (mode & S_IRGRP) ? 'r' : '-';
	str[5] = (mode & S_IWGRP) ? 'w' : '-';
	str[6] = special_bit(mode, S_IXGRP, S_ISGID, 's');
	str[7] = (mode & S_IROTH) ? 'r' : '-';
	str[8] = (mode & S_IWOTH) ? 'w' : '-';
	str[9] = special_bit(mode, S_IXOTH, S_ISVTX, 't');
	str[10] = '\0';
	ft_printf("%s", str);
}

static int	is_device(t_entry *e) {
	return (S_ISCHR(e->st.st_mode) || S_ISBLK(e->st.st_mode));
}

static int	user_len(uid_t uid) {
	struct passwd	*pw;

	pw = getpwuid(uid);
	if (pw)
		return (ft_strlen(pw->pw_name));
	return (num_len(uid));
}

static int	group_len(gid_t gid) {
	struct group	*gr;

	gr = getgrgid(gid);
	if (gr)
		return (ft_strlen(gr->gr_name));
	return (num_len(gid));
}

static void	print_owner(t_entry *e, t_widths *w) {
	struct passwd	*pw;
	struct group	*gr;

	pw = getpwuid(e->st.st_uid);
	if (pw)
		ft_printf(" %s", pw->pw_name);
	else
		ft_printf(" %u", e->st.st_uid);
	print_pad(w->user, user_len(e->st.st_uid));
	gr = getgrgid(e->st.st_gid);
	if (gr)
		ft_printf(" %s", gr->gr_name);
	else
		ft_printf(" %u", e->st.st_gid);
	print_pad(w->group, group_len(e->st.st_gid));
}

void	get_max_widths(t_list *entries, t_widths *w) {
	t_entry	*entry;

	ft_memset(w, 0, sizeof(t_widths));
	while (entries) {
		entry = (t_entry *)entries->content;
		if (num_len(entry->st.st_nlink) > w->nlink)
			w->nlink = num_len(entry->st.st_nlink);
		if (user_len(entry->st.st_uid) > w->user)
			w->user = user_len(entry->st.st_uid);
		if (group_len(entry->st.st_gid) > w->group)
			w->group = group_len(entry->st.st_gid);
		if (is_device(entry)) {
			if (num_len(major(entry->st.st_rdev)) > w->major)
				w->major = num_len(major(entry->st.st_rdev));
			if (num_len(minor(entry->st.st_rdev)) > w->minor)
				w->minor = num_len(minor(entry->st.st_rdev));
		}
		else if (num_len(entry->st.st_size) > w->size)
			w->size = num_len(entry->st.st_size);
		entries = entries->next;
	}
	if (w->major && w->major + 2 + w->minor > w->size)
		w->size = w->major + 2 + w->minor;
}

static void	print_size(t_entry *e, t_widths *w) {
	if (is_device(e)) {
		print_pad(w->size, w->major + 2 + w->minor);
		print_pad(w->major, num_len(major(e->st.st_rdev)));
		ft_printf(" %u,", major(e->st.st_rdev));
		print_pad(w->minor, num_len(minor(e->st.st_rdev)));
		ft_printf(" %u ", minor(e->st.st_rdev));
		return ;
	}
	print_pad(w->size, num_len(e->st.st_size));
	write(1, " ", 1);
	put_long(e->st.st_size);
	write(1, " ", 1);
}

static void	print_date(time_t t) {
	char	*str;
	time_t	now;

	str = ctime(&t);
	now = time(NULL);
	if (t > now || now - t > 31556952 / 2) {
		write(1, str + 4, 7);
		write(1, " ", 1);
		write(1, str + 20, 4);
	}
	else
		write(1, str + 4, 12);
}

void	print_entry(t_entry *e, t_options *opts, t_widths *w) {
	if (opts->l) {
		print_permissions(e->st.st_mode);
		print_pad(w->nlink, num_len(e->st.st_nlink));
		ft_printf(" %d", e->st.st_nlink);
		print_owner(e, w);
		print_size(e, w);
		print_date(e->st.st_mtime);
	}
	if (opts->l && S_ISLNK(e->st.st_mode)) {
		char	buf[1024];
		ssize_t	len;

		len = readlink(e->path, buf, sizeof(buf) - 1);
		if (len > 0)
			buf[len] = '\0';
		else
			buf[0] = '\0';
		ft_printf(" %s -> %s\n", e->name, buf);
	}
	else if (opts->l)
		ft_printf(" %s\n", e->name);
	else
		ft_printf("%s\n", e->name);
}
