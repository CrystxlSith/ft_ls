#ifndef FT_LS_H
# define FT_LS_H

# define OPTIONS "lRrta"
# define NO_FILE ""
#include <dirent.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <pwd.h>
#include <grp.h>
#include <time.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include "libft/libft.h"




typedef struct s_options
{
    int R;
    int r;
    int l;
    int t;
    int a;
    int status;
    int printed;

    char const **paths;

} t_options;

typedef struct s_entry
{
    char        *name;
    char        *path;
    struct stat st;
}   t_entry;

typedef struct s_widths
{
    int nlink;
    int user;
    int group;
    int size;
    int major;
    int minor;
}   t_widths;

/** UTILS */
void	set_options(int c, t_options *opts);
void	parseArgs(int ac, char const *str[], t_options *opts);

/** ENTRY */
t_entry	*new_entry(const char *name, const char *dir_path);
void	free_entry(void *ptr);

/** SORT */
void	entries_sort(t_list **entries, t_options *opts);

/** DISPLAY */
int		num_len(long n);
void	put_long(long n);
void	print_pad(int width, int len);
void	print_permissions(unsigned int mode);
void	get_max_widths(t_list *entries, t_widths *w);
void	print_entry(t_entry *e, t_options *opts, t_widths *w);

/** LIST */
void	print_entries(t_list *entries, t_options *opts);
int		list_one_dir(const char *path, t_options *opts, int print_header);
void	list_directories(t_options *opts);


#endif