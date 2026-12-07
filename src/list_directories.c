#include "ft_ls.h"

int	fill_tab(t_list **entries, int a, const char *str) {
	DIR				*dir;
	struct dirent	*de;
	dir = opendir(str);
	if(dir)
	{
		while ((de = readdir(dir)) != NULL) {
			if (!a && de->d_name[0] == '.')
				continue;
			ft_lstadd_back(entries, ft_lstnew(new_entry(de->d_name, str)));
		}
		closedir(dir);
	}
	else
	{
		ft_putstr_fd("ft_ls: cannot open directory '", 2);
		ft_putstr_fd((char *)str, 2);
		ft_putstr_fd("': ", 2);
		ft_putstr_fd(strerror(errno), 2);
		ft_putstr_fd("\n", 2);
		return (-1);
	}
	return (0);
}

void	print_entries(t_list *entries, t_options *opts) {
	t_widths	w;

	if (opts->l)
		get_max_widths(entries, &w);
	while (entries) {
		print_entry((t_entry *)entries->content, opts, &w);
		entries = entries->next;
	}
}

int	list_one_dir(const char *path, t_options *opts, int print_header) {
	t_list	*entries;
	t_list	*tmp;
	t_entry	*e;

	entries = NULL;
	if (fill_tab(&entries, opts->a, path) < 0) {
		if (opts->status < 1)
			opts->status = 1;
		return (-1);
	}
	if (opts->printed && print_header)
		ft_printf("\n");
	if (print_header)
		ft_printf("%s:\n", path);
	opts->printed = 1;
	entries_sort(&entries, opts);
	if (opts->l) {
		long total = 0;
		tmp = entries;
		while (tmp) {
			total += ((t_entry *)tmp->content)->st.st_blocks;
			tmp = tmp->next;
		}
		ft_printf("total ");
		put_long(total / 2);
		ft_printf("\n");
	}
	print_entries(entries, opts);
	if (opts->R) {
		tmp = entries;
		while (tmp) {
			e = (t_entry *)tmp->content;
			if (S_ISDIR(e->st.st_mode)
				&& ft_strncmp(e->name, ".", 2) != 0
				&& ft_strncmp(e->name, "..", 3) != 0) {
				list_one_dir(e->path, opts, 1);
			}
			tmp = tmp->next;
		}
	}
	ft_lstclear(&entries, free_entry);
	return (0);
}

/* ls -l computes the column widths of the file arguments
** with the folder arguments too */
static void	print_file_args(t_list *files, t_list *dirs, t_options *opts) {
	t_widths	w;
	t_list		*last;

	if (opts->l) {
		last = ft_lstlast(files);
		last->next = dirs;
		get_max_widths(files, &w);
		last->next = NULL;
	}
	while (files) {
		print_entry((t_entry *)files->content, opts, &w);
		files = files->next;
	}
}

void	list_directories(t_options *opts) {
	int			i;
	int			count;
	struct stat	st;
	struct stat	target;
	t_entry		*e;
	t_list		*file_entries;
	t_list		*dir_entries;
	t_list		*tmp;

	if (!opts->paths[0]) {
		if (list_one_dir(".", opts, opts->R) < 0)
			opts->status = 2;
		return ;
	}
	count = 0;
	while (opts->paths[count])
		count++;
	file_entries = NULL;
	dir_entries = NULL;
	i = 0;
	while (opts->paths[i]) {
		if (lstat(opts->paths[i], &st) < 0) {
			ft_putstr_fd("ft_ls: cannot access '", 2);
			ft_putstr_fd((char *)opts->paths[i], 2);
			ft_putstr_fd("': ", 2);
			ft_putstr_fd(strerror(errno), 2);
			ft_putstr_fd("\n", 2);
			opts->status = 2;
		}
		else if (S_ISDIR(st.st_mode))
			ft_lstadd_back(&dir_entries,
				ft_lstnew(new_entry(opts->paths[i], NULL)));
		else if (S_ISLNK(st.st_mode) && !opts->l
			&& stat(opts->paths[i], &target) == 0 && S_ISDIR(target.st_mode)) {
			e = new_entry(opts->paths[i], NULL);
			e->st = target;
			ft_lstadd_back(&dir_entries, ft_lstnew(e));
		}
		else
			ft_lstadd_back(&file_entries,
				ft_lstnew(new_entry(opts->paths[i], NULL)));
		i++;
	}
	if (file_entries) {
		entries_sort(&file_entries, opts);
		print_file_args(file_entries, dir_entries, opts);
		ft_lstclear(&file_entries, free_entry);
		opts->printed = 1;
	}
	entries_sort(&dir_entries, opts);
	tmp = dir_entries;
	while (tmp) {
		if (list_one_dir(((t_entry *)tmp->content)->path, opts,
				count > 1 || opts->R) < 0)
			opts->status = 2;
		tmp = tmp->next;
	}
	ft_lstclear(&dir_entries, free_entry);
}
